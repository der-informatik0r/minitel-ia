#include "url.h"
#include <cctype>
#include <cstdlib>

bool parseUrl(const std::string &text, Url &url) {
  Url out;
  size_t at;
  if (text.compare(0, 8, "https://") == 0) at = 8;
  else if (text.compare(0, 7, "http://") == 0) { at = 7; out.secure = false; out.port = 80; }
  else return false;

  size_t slash = text.find('/', at);
  std::string place = text.substr(at, slash == std::string::npos ? std::string::npos : slash - at);
  if (slash != std::string::npos) out.path = text.substr(slash);
  while (!out.path.empty() && out.path.back() == '/') out.path.pop_back();

  size_t colon = place.find(':');
  out.host = place.substr(0, colon);
  if (colon != std::string::npos) {
    std::string port = place.substr(colon + 1);
    if (port.empty() || port.size() > 5) return false;
    for (char c : port) if (!isdigit((unsigned char) c)) return false;
    out.port = atoi(port.c_str());
    if (out.port < 1 || out.port > 65535) return false;
  }
  if (out.host.empty()) return false;
  for (char c : out.host) if (!isalnum((unsigned char) c) && c != '.' && c != '-') return false;
  for (char c : out.path) if (c <= ' ' || c > '~' || c == '?' || c == '#') return false;
  url = out;
  return true;
}
