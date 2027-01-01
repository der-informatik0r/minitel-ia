// The setup page: a WiFi network of our own with a form on it.
// Runs in the network task.
#pragma once
#include <Arduino.h>
#include "settings.h"

namespace portal {

struct Access {
  String wifi;
  String password;      // new and random each time
};

Access begin(const Settings &saved);
void handle();                                 // call often
bool submitted(Settings &settings, bool &skipTest);   // true once per accepted form
void setMessage(const String &text, bool done = false);   // shown on the page
void end();

}  // namespace portal
