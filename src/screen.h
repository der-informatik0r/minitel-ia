// Everything that writes to the Minitel lives here.
// Only the UI task (setup/loop) may call these functions.
#pragma once
#include <Arduino.h>
#include <vector>
#include "themes.h"

namespace screen {

const int TITLE_ROW = 9;
const int CHAT_TOP = 10;
const int CHAT_BOTTOM = 24;
const int LINE_WIDTH = 39;
const size_t MAX_TYPED = 180;

enum Shade { DIM, NORMAL, BRIGHT };

bool connect();                       // finds the Minitel, sets 4800 baud and modes
bool isAlive();                       // asks the Minitel for a sign of life (up to 1 s)
unsigned long readKey();              // 0 when no key is waiting
void beep();
void releaseLine();                   // after the key Connexion/Fin
bool isPrintable(unsigned long key);
String toUtf8(const std::vector<uint16_t> &text);

void setTheme(const Theme &theme);    // takes effect with the next drawAll or redraw
void drawAll(const String &status);   // art, title bar and an empty chat
void redraw(const String &status);    // everything again, with the chat and input line
void setStatus(const String &status); // changes the title bar, then puts the cursor back

// Chat text, wrapped on whole words. Text may arrive in pieces of any size.
void beginText(Shade shade);
void addText(const String &utf8);
void endText();
bool textOverflowed();                // the last text was too long for one screen

// A small animation on the next chat row, while waiting for the AI.
void beginWait();
void animateWait();                   // call often, it keeps its own pace
void endWait();

// Input line, wrapped over several rows when needed.
void beginInput(const std::vector<uint16_t> &text);
void showInput(const std::vector<uint16_t> &text);   // sends only what changed
void endInput();

// Paging through earlier rows. Only while the input line is active.
bool pageBack();                      // false when there is nothing further
void pageForward();                   // ends at the input line
void endPaging();                     // straight back to the input line
bool isPaging();

// Full-screen picture, see drawing. Close it before using the chat again.
void beginPicture();                  // empty screen
void updatePicture();                 // shows what was drawn since the last call
void endPicture();                    // the picture is complete
void showPicture();                   // the last one again
void closePicture(const String &status);

// The pretended telephone call.
void beginDial(bool sound);
bool animateDial();                   // call often. False when "connected"
void showHungUp(unsigned long seconds);

// Full-screen instructions while the setup page is open.
void showSetup(const String &wifi, const String &password, bool canLeave);
void setupStatus(const String &text);

// Dark screen with something moving, against screen burn.
void beginSleep();
void animateSleep();                  // call often. Wake up with redraw()

}  // namespace screen
