#include "settings.h"
#include <Preferences.h>
#include <nvs_flash.h>

namespace settings {

static const char SPACE[] = "minitel3615";

Settings load() {
  Settings s;
  Preferences store;
  if (!store.begin(SPACE, true)) return s;     // nothing saved yet
  s.wifi = store.getString("wifi", "");
  s.password = store.getString("password", "");
  s.url = store.getString("url", s.url);
  s.model = store.getString("model", s.model);
  s.painter = store.getString("painter", usualPainter(s.url));
  s.key = store.getString("key", "");
  s.theme = store.getString("theme", s.theme);
  store.end();
  return s;
}

bool save(const Settings &s) {
  Preferences store;
  if (!store.begin(SPACE, false)) return false;
  store.putString("wifi", s.wifi);
  store.putString("password", s.password);
  store.putString("url", s.url);
  store.putString("model", s.model);
  store.putString("painter", s.painter);
  store.putString("key", s.key);
  store.putString("theme", s.theme);
  store.end();
  Settings check = load();
  return check.wifi == s.wifi && check.password == s.password && check.url == s.url &&
         check.model == s.model && check.painter == s.painter && check.key == s.key && check.theme == s.theme;
}

String loadTheme() { return load().theme; }

void saveTheme(const String &id) {
  Preferences store;
  if (!store.begin(SPACE, false)) return;
  store.putString("theme", id);
  store.end();
}

bool loadBeep() {
  Preferences store;
  if (!store.begin(SPACE, true)) return false;
  bool on = store.getBool("beep", false);
  store.end();
  return on;
}

void saveBeep(bool on) {
  Preferences store;
  if (!store.begin(SPACE, false)) return;
  store.putBool("beep", on);
  store.end();
}

void eraseEverything() {
  nvs_flash_deinit();
  nvs_flash_erase();
}

}  // namespace settings
