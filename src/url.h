// Splits a service address such as https://api.mistral.ai/v1
#pragma once
#include <string>

struct Url {
  bool secure = true;
  std::string host;
  int port = 443;
  std::string path;      // without a slash at the end
};

// Returns false when the address cannot be used.
bool parseUrl(const std::string &text, Url &url);
