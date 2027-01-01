// The themes: how the terminal looks and how the AI behaves.
// To add one: draw its art in tools/make_art.py, run that, and add an entry in themes.cpp.
#pragma once
#include <Arduino.h>

enum Motion : uint8_t { WIND, SPARKS, FLIGHT };   // animations, see effects

struct Theme {
  const char *id;            // for "*theme ..." and the saved settings
  const char *title;         // shown after "3615"
  const char *greeting;
  const char *personality;   // who the AI is. Rules for the small screen are added by ai
  const uint8_t *art;        // 8 rows, from tools/make_art.py
  size_t artSize;
  Motion motion;
};

namespace themes {

extern const Theme ALL[];
extern const int COUNT;

const Theme *byId(const String &id);     // nullptr when there is no such theme

}  // namespace themes
