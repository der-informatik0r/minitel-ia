// Turns streamed AI text into plain text the Minitel can show.
// Removes emoji and Markdown, replaces typographic characters.
// Input may be cut anywhere, even in the middle of a UTF-8 character.
#pragma once
#include <Arduino.h>

class TextCleaner {
public:
  void reset();
  String feed(const char *utf8);
  String finish();                  // returns what was still held back

private:
  uint32_t code = 0;                // UTF-8 character being assembled
  int missing = 0;                  // bytes it still needs
  char mark = 0;                    // Markdown candidate: * _ ~ or #
  int marks = 0;                    // how many in a row
  char before = '\n';               // last character ahead of the marks
  int newlines = 0;                 // held back, so none are printed at the end
  bool started = false;

  void character(uint32_t c, String &out);
  void plain(const char *text, String &out);
  void settleMarks(char next, String &out);
};
