#include "portal.h"
#include <ArduinoJson.h>
#include <DNSServer.h>
#include <WebServer.h>
#include <WiFi.h>
#include <esp_random.h>
#include "page.h"
#include "themes.h"

namespace portal {

static const char NAME[] = "3615-SETUP";

static WebServer server(80);
static DNSServer dns;
static bool routesReady = false;

static Settings saved, accepted;
static bool haveForm = false, skip = false, done = false;
static String message;

static String randomPassword() {
  static const char letters[] = "abcdefghjkmnpqrstuvwxyz";      // easy to tell apart
  String out;
  for (int i = 0; i < 12; i++) {
    if (i == 4 || i == 8) out += '-';
    uint32_t r;
    do r = esp_random() & 31; while (r >= sizeof(letters) - 1);
    out += letters[r];
  }
  return out;
}

// Only people on our own network may use the page, not those on the home WiFi.
static bool allowed() {
  if (server.client().localIP() == WiFi.softAPIP()) return true;
  server.send(403, "text/plain", "Use the 3615-SETUP network.");
  return false;
}

static void sendJson(const JsonDocument &json) {
  String text;
  serializeJson(json, text);
  server.sendHeader("Cache-Control", "no-store");
  server.send(200, "application/json", text);
}

static void sendState() {
  if (!allowed()) return;
  JsonDocument json;                       // never contains the password or the key
  json["wifi"] = saved.wifi;
  json["url"] = saved.url;
  json["model"] = saved.model;
  json["painter"] = saved.painter;
  json["hasPassword"] = saved.password.length() > 0;
  json["hasKey"] = saved.key.length() > 0;
  json["theme"] = saved.theme;
  for (int i = 0; i < themes::COUNT; i++) {
    json["themes"][i]["id"] = themes::ALL[i].id;
    json["themes"][i]["title"] = themes::ALL[i].title;
  }
  json["message"] = message;
  json["done"] = done;
  sendJson(json);
}

static void sendNetworks() {
  if (!allowed()) return;
  JsonDocument json;
  JsonArray list = json["networks"].to<JsonArray>();
  int found = WiFi.scanComplete();
  if (found == WIFI_SCAN_FAILED) WiFi.scanNetworks(true);
  json["scanning"] = found < 0;
  for (int i = 0; i < found && i < 30; i++) {
    if (WiFi.SSID(i).length() > 0) list.add(WiFi.SSID(i));
  }
  sendJson(json);
  if (found >= 0 && server.hasArg("again")) {
    WiFi.scanDelete();
    WiFi.scanNetworks(true);
  }
}

static void receiveForm() {
  if (!allowed()) return;
  Settings form;
  form.wifi = server.arg("wifi");
  form.password = server.arg("password");
  form.url = server.arg("url");
  form.model = server.arg("model");
  form.painter = server.arg("painter");
  form.key = server.arg("key");
  form.theme = server.arg("theme");
  form.url.trim();
  form.model.trim();
  form.painter.trim();
  form.key.trim();
  String error = settings::merge(saved, form, accepted);
  JsonDocument json;
  json["error"] = error;
  if (error.length() == 0) {
    haveForm = true;
    skip = server.arg("skip") == "1";
    message = "Checking...";
  }
  sendJson(json);
}

Access begin(const Settings &current) {
  saved = current;
  haveForm = done = false;
  message = "";
  Access access = {NAME, randomPassword()};

  WiFi.setAutoReconnect(false);
  WiFi.disconnect();
  WiFi.mode(WIFI_AP_STA);
  WiFi.softAP(access.wifi, access.password, 1, 0, 2);
  dns.start();                             // every address leads to the setup page
  WiFi.scanNetworks(true);

  if (!routesReady) {
    server.on("/", HTTP_GET, []() {
      if (!allowed()) return;
      server.sendHeader("Cache-Control", "no-store");
      server.send_P(200, "text/html; charset=utf-8", PAGE);
    });
    server.on("/state", HTTP_GET, sendState);
    server.on("/networks", HTTP_GET, sendNetworks);
    server.on("/save", HTTP_POST, receiveForm);
    server.onNotFound([]() {               // makes phones open the page by themselves
      if (!allowed()) return;
      server.sendHeader("Location", "http://" + WiFi.softAPIP().toString() + "/");
      server.send(302, "text/plain", "");
    });
    routesReady = true;
  }
  server.begin();
  return access;
}

void handle() { server.handleClient(); }

bool submitted(Settings &settings, bool &skipTest) {
  if (!haveForm) return false;
  haveForm = false;
  settings = accepted;
  skipTest = skip;
  return true;
}

void setMessage(const String &text, bool isDone) {
  message = text;
  done = isDone;
}

void end() {
  server.stop();
  dns.stop();
  WiFi.scanDelete();
  WiFi.softAPdisconnect(true);
  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  saved = accepted = Settings();
}

}  // namespace portal
