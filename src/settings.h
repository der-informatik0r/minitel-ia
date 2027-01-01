// What the user enters on the setup page. Kept in the ESP32's flash, not in the code.
// Never print the password or the key.
#pragma once
#include <Arduino.h>

struct Settings {
  String wifi;
  String password;
  String url = "https://api.mistral.ai/v1";
  String model = "mistral-small-2603";
  String painter;                     // model for drawings, "" for the same one
  String key;
  String theme = "mistral";

  bool complete() const { return wifi.length() > 0 && url.length() > 0 && model.length() > 0; }
};

namespace settings {

String usualPainter(const String &url);   // for services whose models we know

Settings load();
bool save(const Settings &settings);
String loadTheme();
void saveTheme(const String &id);     // only the theme, when it is changed on the Minitel
bool loadBeep();                      // sounds on or off
void saveBeep(bool on);
void eraseEverything();               // also WiFi data left by older firmware

// Combines the form with what is saved: an empty password or key means "keep it",
// but only for the same WiFi or the same service. Returns "" or what is wrong.
String merge(const Settings &saved, const Settings &form, Settings &result);

}  // namespace settings
