#include "settings.h"
#include "themes.h"
#include "url.h"

namespace settings {

static bool clean(const String &text) {          // printable ASCII without spaces
  for (unsigned int i = 0; i < text.length(); i++) if (text[i] <= ' ' || text[i] > '~') return false;
  return true;
}

String usualPainter(const String &url) {
  return url == "https://api.mistral.ai/v1" ? "mistral-5-flash" : "";
}

String merge(const Settings &saved, const Settings &form, Settings &result) {
  Settings s = form;
  Url url;
  if (s.wifi.length() == 0) return "Please choose a WiFi network.";
  if (s.wifi.length() > 32) return "The WiFi name is too long.";
  if (!parseUrl(s.url.c_str(), url) || s.url.length() > 200)
    return "The service address must look like https://api.mistral.ai/v1";
  if (s.model.length() == 0 || s.model.length() > 100 || !clean(s.model)) return "Please enter a model name.";
  if (s.painter.length() > 100 || !clean(s.painter)) return "The drawing model has a wrong name.";
  if (s.key.length() > 300 || !clean(s.key)) return "The API key contains spaces or special characters.";

  if (s.password.length() == 0 && s.wifi == saved.wifi) s.password = saved.password;
  if (s.password.length() > 0 && (s.password.length() < 8 || s.password.length() > 64))
    return "A WiFi password has 8 to 63 characters.";

  // Never send a saved key to a different service.
  if (s.key.length() == 0 && s.url == saved.url) s.key = saved.key;
  if (s.key.length() == 0 && url.secure) return "Please enter the API key.";
  if (themes::byId(s.theme) == nullptr) s.theme = saved.theme;
  result = s;
  return "";
}

}  // namespace settings
