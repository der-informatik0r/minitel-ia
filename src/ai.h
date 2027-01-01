// The AI: any service with an OpenAI-style /v1/chat/completions. Knows nothing about the
// screen, the keyboard or tasks, so it can later be replaced by a call to a server.
#pragma once
#include <Arduino.h>
#include <functional>
#include "settings.h"

namespace ai {

typedef std::function<void(const char *text)> Emit;   // receives the answer piece by piece
typedef std::function<bool()> Cancelled;              // true when nobody wants the answer any more

// Which service to use. Call before the first question and after changes.
void configure(const Settings &settings);

// Asks for a tiny answer. Returns "" or a message for the user.
String test();

// Call when WiFi is up. Sets the clock, which certificate checks need.
void prepare();

// Call when WiFi is lost, or now and then with onlyIfUnused, to free the connection.
void hangUp(bool onlyIfUnused);

// Blocks until the answer is complete. Returns "" or a message for the user.
// personality says who the AI is, see themes.
String answer(const String &question, bool newChat, const char *personality, const Emit &emit,
              const Cancelled &cancelled);

// Draws a picture. emit receives SVG, see drawing. The painter knows its last picture.
String draw(const String &order, const Emit &emit, const Cancelled &cancelled);

}  // namespace ai
