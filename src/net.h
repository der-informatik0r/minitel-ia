// WiFi and AI requests, in their own FreeRTOS task. Never touches the Minitel:
// everything for the screen is passed on through a queue, read with poll().
#pragma once
#include <Arduino.h>

namespace net {

enum EventType : uint8_t {
  STATUS,
  TEXT,           // a piece of the answer
  PAINTING,       // the text is over, a picture will follow
  SVG,            // a piece of the picture
  DONE, FAILED,
  SETUP,          // setup page is open: "0" or "1" (may be left), WiFi name, password, one per line
  SETUP_STATUS,
  SETUP_DONE,     // the chosen theme
};

struct Event {
  EventType type;
  uint32_t request;     // which question it belongs to
  char text[100];
};

void begin();
void ask(const String &question, bool newChat, const char *personality);   // personality must stay valid
void cancel();                  // drops the answer in progress
void openSetup();
void leaveSetup();              // works only when a setup is already saved
void eraseEverything();         // forgets all settings and restarts
bool poll(Event &event);        // false when there is nothing new

}  // namespace net
