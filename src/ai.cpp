// Chat completions, streamed. Written for Mistral (https://docs.mistral.ai/api/endpoint/chat)
// and usable with other services that offer the same interface.
#include "ai.h"
#include <ArduinoJson.h>
#include <NetworkClientSecure.h>
#include <time.h>
#include <string>
#include <vector>
#include "httpstream.h"
#include "url.h"

namespace ai {

static const int MAX_TOKENS = 450;
static const int MAX_TOKENS_REASONING = 2000;    // hidden thinking counts too
static const int MAX_TOKENS_PICTURE = 16000;    // usually 2000 to 6000, most of it thinking
static const size_t MAX_HISTORY = 6;             // messages: three questions, three answers
static const size_t MAX_HISTORY_BYTES = 5000;
static const size_t MAX_ANSWER_BYTES = 2000;     // kept for the history; the screen gets everything

static const unsigned long CONNECT_TIMEOUT = 10000;
static const unsigned long FIRST_TIMEOUT = 30000;  // until the first byte
static const unsigned long QUIET_TIMEOUT = 15000;  // between two pieces
static const unsigned long PICTURE_TIMEOUT = 90000; // both, some models think in silence
static const unsigned long REUSED_TIMEOUT = 10000; // first byte on a connection kept open
static const unsigned long KEEP_OPEN = 120000;     // unused connection

// Added to the personality of every theme.
static const char SCREEN_RULES[] =
  " If you are not sure, say so. "
  "Reply in the language of the user's last message. "
  "The screen has 39 columns and 15 rows, so be concise: usually 60 to 100 words, less "
  "for simple questions, and never more than 220. Write plain text only: no Markdown, no emoji, no tables. For a list, "
  "start each line with a hyphen."
  " Never use ASCII art. A painter can draw pictures on this screen for you. Only when the "
  "user asks for a drawing or picture, or for a change to the last one, answer with one short "
  "sentence, followed by an order to the painter in English on its own line, like this: "
  "[DRAW: a sleeping cat on a red sofa, seen from the front]";

static const char PAINTER[] =
  "You draw pictures for a small screen with grey blocks. Answer with only an SVG picture: "
  "<svg viewBox=\"0 0 100 70\">. Allowed elements: rect, circle, ellipse, line, polyline, "
  "polygon. No path, g, text, gradients, transform or opacity. Colours are greys only: #000 "
  "#242424 #494949 #6d6d6d #929292 #b6b6b6 #dbdbdb #fff. The screen shows about 80 x 70 "
  "blocks, so details smaller than 2 units get lost. Begin with a background rect that covers "
  "everything, then work from the back to the front. Use 20 to 50 shapes, make the subject "
  "large and recognisable, and give touching areas clearly different greys. If the user asks "
  "to change your last picture, send the whole picture again and keep the rest of it as it was. "
  "No comments in the SVG. Keep your thinking short: choose a simple composition at once, do "
  "not work out or check every coordinate beforehand, and start writing the SVG.";

struct Message {
  bool fromUser;
  std::string text;
};
static std::vector<Message> history;

// ---------------------------------------------------------------- service

static Url url;
static std::string key;

// Services differ in what they accept. When one refuses a setting, the next one is tried.
static const char *const EFFORTS[] = {"none", "low", nullptr};    // nullptr: leave it out
struct Model {
  std::string name;
  int effort = 0;
  bool newTokenName = false;                     // "max_completion_tokens" instead of "max_tokens"
};
static Model chat, painter;

static std::string lastOrder, lastPicture;       // so that a picture can be changed
static const size_t MAX_PICTURE_BYTES = 9000;

void configure(const Settings &settings) {
  hangUp(false);
  parseUrl(settings.url.c_str(), url);
  chat = {settings.model.c_str(), 0, false};
  painter = {settings.painter.length() > 0 ? settings.painter.c_str() : settings.model.c_str(), 1, false};
  key = settings.key.c_str();
  history.clear();
  lastPicture = "";
}

// Changes the request after a refusal. Returns false when there is nothing left to change.
static bool adapt(Model &model, const std::string &errorBody) {
  if (EFFORTS[model.effort] != nullptr && errorBody.find("reasoning") != std::string::npos) {
    model.effort++;
    Serial.printf("Reasoning effort is now: %s\n", EFFORTS[model.effort] ? EFFORTS[model.effort] : "not sent");
    return true;
  }
  if (!model.newTokenName && errorBody.find("max_tokens") != std::string::npos) {
    model.newTokenName = true;
    Serial.println("Now using max_completion_tokens.");
    return true;
  }
  return false;
}

// ---------------------------------------------------------------- clock

void prepare() { configTime(0, 0, "pool.ntp.org", "time.cloudflare.com"); }

static bool clockIsSet() { return time(nullptr) > 1767225600; }   // 2026-01-01

// ---------------------------------------------------------------- request

static void trimHistory() {
  size_t bytes = 0;
  for (const Message &m : history) bytes += m.text.size();
  // Always drop a question together with its answer.
  while (history.size() >= 2 && (history.size() > MAX_HISTORY || bytes > MAX_HISTORY_BYTES)) {
    bytes -= history[0].text.size() + history[1].text.size();
    history.erase(history.begin(), history.begin() + 2);
  }
}

static void addMessage(JsonArray messages, const char *role, const std::string &text) {
  JsonObject message = messages.add<JsonObject>();
  message["role"] = role;
  message["content"] = text;
}

static JsonArray beginBody(JsonDocument &json, const Model &model, int maxTokens) {
  json["model"] = model.name;
  json["stream"] = true;
  json[model.newTokenName ? "max_completion_tokens" : "max_tokens"] = maxTokens;
  if (EFFORTS[model.effort] != nullptr) json["reasoning_effort"] = EFFORTS[model.effort];
  return json["messages"].to<JsonArray>();
}

static std::string chatBody(const char *question, const char *personality) {
  char today[48];
  time_t now = time(nullptr);
  strftime(today, sizeof(today), " Today's real date is %Y-%m-%d.", gmtime(&now));

  JsonDocument json;
  JsonArray messages = beginBody(json, chat, chat.effort == 0 ? MAX_TOKENS : MAX_TOKENS_REASONING);
  addMessage(messages, "system", std::string(personality) + SCREEN_RULES + today);
  for (const Message &m : history) addMessage(messages, m.fromUser ? "user" : "assistant", m.text);
  addMessage(messages, "user", question);

  std::string body;
  serializeJson(json, body);
  return body;
}

static std::string pictureBody(const char *order) {
  JsonDocument json;
  JsonArray messages = beginBody(json, painter, MAX_TOKENS_PICTURE);
  addMessage(messages, "system", PAINTER);
  if (!lastPicture.empty()) {
    addMessage(messages, "user", lastOrder);
    addMessage(messages, "assistant", lastPicture);
  }
  addMessage(messages, "user", order);

  std::string body;
  serializeJson(json, body);
  return body;
}

static String describeStatus(int status) {
  switch (status) {
    case 401:
    case 403: return "The AI service refused the API key.";
    case 402: return "No credit left with the AI service.";
    case 404: return "Address or model not found. Check both.";
    case 429: return "Too many requests, or the quota is used up. Wait a moment.";
  }
  if (status >= 500) return "The AI service has a problem (" + String(status) + "). Please try again.";
  return "The AI service refused the request (" + String(status) + ").";
}

// ---------------------------------------------------------------- answer

struct Reply {
  std::string text;             // for later requests
  size_t maxText = MAX_ANSWER_BYTES;
  bool gotText = false;
  bool finished = false;        // the AI said it is done
  bool cutOff = false;          // the answer became too long
  bool broken = false;          // the AI reported an error mid-answer
  std::string errorBody;
};

static void addText(Reply &reply, const char *text, const Emit &emit) {
  if (text == nullptr || *text == 0) return;
  reply.gotText = true;
  if (reply.text.size() + strlen(text) <= reply.maxText) reply.text += text;
  emit(text);
}

// One line of the event stream, such as: data: {"choices":[{"delta":{"content":"Hi"}}]}
static void handleLine(Reply &reply, const std::string &line, const Emit &emit) {
  if (line.compare(0, 5, "data:") != 0) return;
  const char *data = line.c_str() + 5;
  while (*data == ' ') data++;
  if (strcmp(data, "[DONE]") == 0) { reply.finished = true; return; }

  JsonDocument json;
  if (deserializeJson(json, data)) { reply.broken = true; return; }
  if (json["choices"].isNull()) {
    if (!json["error"].isNull() || json["object"] == "error") reply.broken = true;
    return;
  }
  JsonObject choice = json["choices"][0];
  JsonVariant content = choice["delta"]["content"];
  if (content.is<const char *>()) {
    addText(reply, content.as<const char *>(), emit);
  } else {
    for (JsonObject part : content.as<JsonArray>()) {        // skips "thinking" parts
      if (part["type"] == "text") addText(reply, part["text"].as<const char *>(), emit);
    }
  }
  const char *reason = choice["finish_reason"];
  if (reason != nullptr) {
    if (strcmp(reason, "error") == 0) reply.broken = true;
    else reply.finished = true;
    if (strcmp(reason, "length") == 0) reply.cutOff = true;
  }
  if (!json["usage"].isNull()) {
    Serial.printf("Tokens: %d in, %d out\n", json["usage"]["prompt_tokens"].as<int>(),
                  json["usage"]["completion_tokens"].as<int>());
  }
}

// The connection stays open between questions: setting one up takes seconds.
static NetworkClientSecure secureClient;
static NetworkClient plainClient;                 // http://, for a computer in the same network

static NetworkClient &link() { return url.secure ? secureClient : plainClient; }
static unsigned long lastUse = 0;

void hangUp(bool onlyIfUnused) {
  if (lastUse == 0 || (onlyIfUnused && millis() - lastUse < KEEP_OPEN)) return;
  link().stop();
  lastUse = 0;
}

static bool connect() {
  unsigned long start = millis();
  link().stop();
  secureClient.useBuiltinCACertBundle();           // the certificate is always verified
  secureClient.setHandshakeTimeout(CONNECT_TIMEOUT / 1000);
  if (link().connect(url.host.c_str(), url.port, CONNECT_TIMEOUT)) {
    Serial.printf("Connected after %lu ms\n", millis() - start);
    return true;
  }
  char reason[100] = "";
  int code = !url.secure ? 0 : secureClient.lastError(reason, sizeof(reason));
  Serial.printf("Connection failed: %d %s\n", code, reason);
  link().stop();
  return false;
}

static bool send(const std::string &body) {
  std::string head = "POST " + url.path + "/chat/completions HTTP/1.1\r\nHost: " + url.host +
                     (url.port == (url.secure ? 443 : 80) ? "" : ":" + std::to_string(url.port)) +
                     "\r\nContent-Type: application/json\r\nAccept: text/event-stream"
                     "\r\nContent-Length: " + std::to_string(body.size()) +
                     (key.empty() ? "" : "\r\nAuthorization: Bearer " + key) + "\r\n\r\n";
  return link().write((const uint8_t *) head.data(), head.size()) == head.size() &&
         link().write((const uint8_t *) body.data(), body.size()) == body.size();
}

enum Outcome { COMPLETE, DROPPED, TIMED_OUT, CANCELLED };

static Outcome receive(HttpStream &http, const Reply &reply, unsigned long firstTimeout,
                       unsigned long quietTimeout, const Cancelled &cancelled) {
  unsigned long start = millis(), lastData = start;
  bool first = true;
  uint8_t buffer[256];
  while (!http.complete && !reply.broken) {
    if (cancelled()) return CANCELLED;
    int count = link().available() > 0 ? link().read(buffer, sizeof(buffer)) : 0;
    if (count > 0) {
      http.feed(buffer, count);
      lastData = millis();
      if (first && reply.gotText) {
        first = false;
        Serial.printf("First text %lu ms after sending\n", millis() - start);
      }
      continue;
    }
    if (!link().connected()) return DROPPED;
    unsigned long quiet = millis() - lastData;
    if (reply.finished && quiet > 1000) return DROPPED;      // only the end mark is missing
    if (quiet > (http.status == 0 ? firstTimeout : quietTimeout)) return TIMED_OUT;
    delay(10);
  }
  return COMPLETE;
}

static bool remember = true;

String test() {
  remember = false;
  String error = answer("Reply with the single word OK.", true, "", [](const char *) {}, []() { return false; });
  remember = true;
  return error;
}

static bool waitForClock(const Cancelled &cancelled) {
  for (int i = 0; i < 100 && !clockIsSet(); i++) {
    if (cancelled()) return true;
    delay(100);
  }
  if (!clockIsSet()) prepare();
  return clockIsSet();
}

// Sends a request and receives the answer. makeBody is called again after adapt().
// Returns "" or a message for the user. reply.finished tells whether all of it arrived.
static String request(Model &model, bool isPicture, const std::function<std::string()> &makeBody,
                      Reply &reply, const Emit &emit, const Cancelled &cancelled) {
  if (!waitForClock(cancelled)) return "The clock is not set yet (no time server). Please try again.";

  std::string body = makeBody();
  hangUp(true);
  bool reused = lastUse != 0 && link().connected();
  const size_t maxText = reply.maxText;

  while (true) {
    if (cancelled()) return "";
    if (!reused && !connect()) {
      lastUse = 0;
      return "No connection to the AI service. Please try again.";
    }
    reply = Reply();
    reply.maxText = maxText;
    HttpStream *current = nullptr;
    HttpStream http([&](const std::string &line) {
      if (current->status == 200) handleLine(reply, line, emit);
      else if (reply.errorBody.size() < 1000) reply.errorBody += line.substr(0, 1000);
    });
    current = &http;

    unsigned long first = isPicture ? PICTURE_TIMEOUT : reused ? REUSED_TIMEOUT : FIRST_TIMEOUT;
    Outcome outcome = DROPPED;
    if (send(body)) outcome = receive(http, reply, first, isPicture ? PICTURE_TIMEOUT : QUIET_TIMEOUT, cancelled);

    if (reused && http.status == 0 && (outcome == DROPPED || outcome == TIMED_OUT)) {
      Serial.println("The open connection had gone stale, making a new one.");
      reused = false;
      continue;
    }
    if (http.status != 200) http.finish();           // a cut-off event line is of no use

    if (outcome == COMPLETE && http.status == 200 && !reply.broken) {
      lastUse = millis();
    } else {
      link().stop();
      lastUse = 0;
    }
    if (outcome == CANCELLED) {
      reply.finished = false;
      return "";
    }

    if ((http.status == 400 || http.status == 422) && adapt(model, reply.errorBody)) {
      body = makeBody();
      reused = false;
      continue;
    }
    if (http.status != 0 && http.status != 200) {
      Serial.printf("The AI service answered with HTTP %d\n", http.status);
      if (http.status != 401 && http.status != 403) Serial.println(reply.errorBody.c_str());
      return describeStatus(http.status);
    }
    if (reply.broken) return "The AI service stopped with an error. Please try again.";
    if (!reply.finished) {
      if (outcome == TIMED_OUT) return "The AI service took too long. Please try again.";
      return "The connection to the AI service dropped. Please try again.";
    }
    return "";
  }
}

String answer(const String &question, bool newChat, const char *personality, const Emit &emit,
              const Cancelled &cancelled) {
  if (newChat) {
    history.clear();
    lastPicture = "";
  }
  Reply reply;
  String error = request(chat, false, [&]() { return chatBody(question.c_str(), personality); },
                         reply, emit, cancelled);
  if (error.length() > 0 || !reply.finished) return error;
  if (reply.cutOff) emit(" [...]");
  if (reply.gotText && remember) {
    history.push_back({true, question.c_str()});
    history.push_back({false, reply.text});
    trimHistory();
  }
  return "";
}

String draw(const String &order, const Emit &emit, const Cancelled &cancelled) {
  Reply reply;
  reply.maxText = MAX_PICTURE_BYTES;
  String error = request(painter, true, [&]() { return pictureBody(order.c_str()); }, reply, emit, cancelled);
  if (error.length() == 0 && reply.cutOff && !reply.gotText)
    return "The painter got lost in thought. Please send it again.";
  if (error.length() == 0 && reply.finished && !reply.cutOff && reply.text.size() < MAX_PICTURE_BYTES - 100) {
    lastOrder = order.c_str();
    lastPicture = reply.text;
  }
  return error;
}

}  // namespace ai
