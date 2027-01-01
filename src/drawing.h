// Pictures by the AI: turns simple SVG into blocks. Knows nothing about the Minitel.
// Understands rect, circle, ellipse, line, polyline and polygon with fill and stroke.
#pragma once
#include <Arduino.h>

namespace drawing {

const int COLUMNS = 40, ROWS = 23;             // characters, each 2 x 3 blocks

// One character has only two shades, from 0 (black) to 7 (white).
struct Cell {
  uint8_t ink, paper;                          // the same when the cell has one shade
  uint8_t blocks;                              // where the ink is, top left block first
  bool operator==(const Cell &o) const { return ink == o.ink && paper == o.paper && blocks == o.blocks; }
};

void begin();                                  // empty canvas
int feed(const char *svg);                     // a piece of any size. Returns how many shapes were drawn
Cell cell(int column, int row);                // from 0

// Finds the note "[DRAW: a cat]" with which the chat AI orders a picture.
class OrderFilter {
 public:
  void reset();
  String feed(const char *text);               // returns the text without the note
  String finish();                             // what is left when the answer is over
  bool ordered() const { return found; }
  const String &order() const { return note; } // what to draw

 private:
  bool found = false, inside = false;
  String held, note;
};

}  // namespace drawing
