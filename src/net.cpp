#include "net.h"
#include <WiFi.h>
#include <atomic>
#include "ai.h"
#include "drawing.h"
#include "portal.h"
#include "settings.h"

namespace net {

struct Request {
  uint32_t id;
  bool newChat;
  const char *personality;
  char question[600];           // 180 characters of up to 3 bytes
};

static QueueHandle_t events, requests;
static std::atomic<uint32_t> wanted{0};   // the request whose answer is still wanted
static std::atomic<bool> setupWanted{false}, leaveWanted{false}, eraseWanted{false};
static std::atomic<int> dropReason{0};     // why WiFi was lost last
static Settings current;

static void post(EventType type, uint32_t id, const char *text) {
  Event event;
  do {                                    // long text is split over several events
    event.type = type;
    event.request = id;
    strlcpy(event.text, text, sizeof(event.text));
    text += strlen(event.text);
    if (type <= FAILED && type != STATUS && id != wanted) return;
    xQueueSend(events, &event, portMAX_DELAY);
  } while ((type == TEXT || type == SVG) && *text);
}

static int before = -1;

static void watchWifi() {
  static unsigned long downSince = 0;
  int now = WiFi.status() == WL_CONNECTED;
  if (now != before) {
    post(STATUS, 0, now ? "EN LIGNE" : before < 0 ? "CONNEXION..." : "HORS LIGNE");
    Serial.println(now ? "WiFi connected." : "WiFi not connected.");
    if (now) ai::prepare();
    else ai::hangUp(false);
    before = now;
    downSince = millis();
  }
  if (!now && millis() - downSince > 20000) {
    Serial.println("WiFi: trying again.");
    WiFi.disconnect();
    WiFi.begin(current.wifi, current.password);
    downSince = millis();
  }
}

static void tell(const String &text, bool done = false) {
  portal::setMessage(text, done);
  post(SETUP_STATUS, 0, text.c_str());
}

// Returns "" or what went wrong.
static String tryWifi(const Settings &s) {
  WiFi.scanDelete();
  WiFi.disconnect();
  delay(100);
  dropReason = 0;
  WiFi.begin(s.wifi, s.password);
  for (unsigned long start = millis(); millis() - start < 20000;) {
    if (WiFi.status() == WL_CONNECTED) return "";
    portal::handle();
    delay(5);
  }
  WiFi.disconnect();                      // or the search would disturb our own network
  if (dropReason == WIFI_REASON_NO_AP_FOUND) return "This WiFi was not found. It must be a 2.4 GHz network.";
  if (dropReason == WIFI_REASON_AUTH_FAIL || dropReason == WIFI_REASON_4WAY_HANDSHAKE_TIMEOUT ||
      dropReason == WIFI_REASON_HANDSHAKE_TIMEOUT) return "The WiFi password seems to be wrong.";
  return "No connection to this WiFi (" + String((int) dropReason) + "). Please try again.";
}

static void runSetup() {
  setupWanted = leaveWanted = false;
  ai::hangUp(false);
  current.theme = settings::loadTheme();  // it may have been changed on the Minitel
  portal::Access access = portal::begin(current);
  post(SETUP, 0, (String(current.complete() ? "1\n" : "0\n") + access.wifi + "\n" + access.password).c_str());
  Serial.println("Setup page is open.");

  while (!(leaveWanted && current.complete()) && !eraseWanted) {
    portal::handle();
    delay(5);
    Settings entered;
    bool skipTest;
    if (!portal::submitted(entered, skipTest)) continue;

    String error;
    if (!skipTest) {
      tell("Testing the WiFi...");
      error = tryWifi(entered);
      if (error.length() == 0) {
        tell("Testing the AI service...");
        for (int i = 0; i < 300; i++) { portal::handle(); delay(5); }   // lets the page show it
        ai::prepare();
        ai::configure(entered);
        error = ai::test();
        ai::hangUp(false);
      }
    }
    if (error.length() == 0 && !settings::save(entered)) error = "The settings could not be saved.";
    if (error.length() > 0) {
      tell(error);
      continue;
    }
    current = entered;
    tell("Saved. Enjoy your Minitel!", true);
    for (int i = 0; i < 700; i++) { portal::handle(); delay(5); }
    break;
  }
  portal::end();
  leaveWanted = false;
  ai::configure(current);
  before = -1;
  if (WiFi.status() != WL_CONNECTED || WiFi.SSID() != current.wifi) WiFi.begin(current.wifi, current.password);
  post(SETUP_DONE, 0, current.theme.c_str());
}

static void task(void *) {
  current = settings::load();
  WiFi.persistent(false);                 // the WiFi password is kept in one place only
  WiFi.onEvent([](WiFiEvent_t, WiFiEventInfo_t info) {
    dropReason = info.wifi_sta_disconnected.reason;
    Serial.printf("WiFi: disconnected, reason %d\n", (int) dropReason);
  }, ARDUINO_EVENT_WIFI_STA_DISCONNECTED);
  WiFi.mode(WIFI_STA);
  if (current.complete()) {
    ai::configure(current);
    WiFi.begin(current.wifi, current.password);
  } else {
    setupWanted = true;
  }

  static Request request;
  while (true) {
    if (setupWanted) runSetup();
    if (eraseWanted) {
      settings::eraseEverything();
      ESP.restart();
    }
    watchWifi();
    if (xQueueReceive(requests, &request, pdMS_TO_TICKS(250)) != pdTRUE) {
      ai::hangUp(true);
      continue;
    }
    uint32_t id = request.id;
    if (id != wanted) continue;
    if (WiFi.status() != WL_CONNECTED) {
      post(FAILED, id, "No WiFi. Your message was not sent.");
      continue;
    }
    static drawing::OrderFilter filter;
    filter.reset();
    auto postText = [id](const String &text) { if (text.length() > 0) post(TEXT, id, text.c_str()); };
    auto cancelled = [id]() { return id != wanted; };
    String error = ai::answer(request.question, request.newChat, request.personality,
                              [&](const char *text) { postText(filter.feed(text)); }, cancelled);
    postText(filter.finish());
    if (error.length() == 0 && filter.ordered() && !cancelled()) {
      post(PAINTING, id, "");
      String order = filter.order().length() > 0 ? filter.order() : String(request.question);
      Serial.printf("Drawing: %s\n", order.c_str());
      error = ai::draw(order, [id](const char *svg) { post(SVG, id, svg); }, cancelled);
    }
    if (error.length() > 0) post(FAILED, id, error.c_str());
    else post(DONE, id, "");
    Serial.printf("Free heap %u, lowest %u, largest block %u, network stack left %u\n",
                  ESP.getFreeHeap(), ESP.getMinFreeHeap(), ESP.getMaxAllocHeap(),
                  (unsigned) uxTaskGetStackHighWaterMark(NULL));
  }
}

void begin() {
  events = xQueueCreate(12, sizeof(Event));
  requests = xQueueCreate(2, sizeof(Request));
  xTaskCreatePinnedToCore(task, "net", 16384, NULL, 1, NULL, 0);
}

void ask(const String &question, bool newChat, const char *personality) {
  static Request request;
  request.id = ++wanted;
  request.newChat = newChat;
  request.personality = personality;
  strlcpy(request.question, question.c_str(), sizeof(request.question));
  if (xQueueSend(requests, &request, 0) != pdTRUE) {
    Event event = {FAILED, request.id, "Still busy. Please send it again."};
    xQueueSend(events, &event, 0);
  }
}

void cancel() { ++wanted; }

void openSetup() {
  cancel();
  setupWanted = true;
}

void leaveSetup() { leaveWanted = true; }

void eraseEverything() {
  cancel();
  eraseWanted = true;
}

bool poll(Event &event) {
  while (xQueueReceive(events, &event, 0) == pdTRUE) {
    if (event.type == STATUS || event.type > FAILED || event.request == wanted) return true;
  }
  return false;
}

}  // namespace net
