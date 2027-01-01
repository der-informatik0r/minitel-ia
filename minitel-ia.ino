/*
  minitel-ia: an AI chat terminal on a Minitel 1B.
  Copyright (C) 2026 der-informatik0r. License: GPL-3.0, see LICENSE.
  https://github.com/der-informatik0r/minitel-ia

  WiFi, AI service and key are entered on a setup page, see portal.

  Board  : ESP32 Dev Module, partition scheme "Huge APP" (see sketch.yaml)
  Library: https://github.com/eserandour/Minitel1B_Hard (thank you, Eric Sérandour!) and ArduinoJson
  USB serial monitor: 115200 baud. Send M to look for the Minitel again.

  Never connect the Mini 560 power module and USB at the same time.

  screen     everything that writes to the Minitel, used by this task only
  drawing    pictures described by the AI; dial pretends to make a telephone call
  net        WiFi and requests, in a separate task; talks to us through a queue
  ai         the AI itself (Mistral or any OpenAI-style service)
  themes     art, title and AI personality; effects has their animations
  portal     the setup page (page.h) on our own WiFi network
  settings   saving and checking what was entered
  httpstream HTTP response parsing for ai
  textclean  Markdown, emoji and special characters to plain text
*/

#include <Minitel1B_Hard.h>   // key names
#include <vector>
#include "src/drawing.h"
#include "src/net.h"
#include "src/screen.h"
#include "src/settings.h"
#include "src/textclean.h"
#include "src/themes.h"

static enum {
  IDLE, WAITING, ANSWERING, SETUP,
  DRAWING,          // a picture is arriving
  PICTURE,          // it is complete, any key leads back to the chat
  DIALING, HUNG_UP,
} state = IDLE;
static bool linked = false;
static bool started = false;            // a chat exists, so reconnecting brings it back
static bool asleep = false;
static unsigned long lastKey = 0;       // time of the last key or answer
static unsigned long lastCheck = 0;     // time of the last sign of life
static const unsigned long SLEEP_AFTER = 5 * 60 * 1000UL;
static const unsigned long CHECK_EVERY = 10000;
static bool newChat = true;             // the next question starts a new conversation
static std::vector<uint16_t> typed;     // also filled while an answer is arriving
static std::vector<uint16_t> lastSent;  // put back on the input line when sending fails
static String status = "CONNEXION...";
static String setupWifi, setupPassword, setupText;
static bool setupCanLeave = false;
static TextCleaner cleaner;
static bool painting = false;           // waiting for a picture, or receiving it
static bool havePicture = false;
static bool beepOn = false;
static unsigned long sentAt = 0;        // time of the last question
static unsigned long connectedAt = 0, callSeconds = 0;
static unsigned long lineKeyAt = 0;
static const unsigned long LONG_ANSWER = 5000;
static const Theme *theme = &themes::ALL[0];

static void say(screen::Shade shade, const String &text) {
  screen::beginText(shade);
  screen::addText(text);
  screen::endText();
}

static void prompt() {
  state = IDLE;
  screen::beginInput(typed);
}

static void useTheme(const String &id) {
  const Theme *found = themes::byId(id);
  if (found != nullptr) theme = found;
  screen::setTheme(*theme);
}

static void startChat() {
  net::cancel();
  painting = false;
  newChat = true;
  typed.clear();
  screen::drawAll(status);
  say(screen::DIM, theme->greeting);
  prompt();
}

static void help() {
  screen::endInput();
  say(screen::DIM, "ENVOI send   CORRECTION delete");
  say(screen::DIM, "ANNULATION clear   SOMMAIRE new chat");
  say(screen::DIM, "RETOUR page up     SUITE page down");
  say(screen::DIM, "CONNEXION/FIN hang up");
  say(screen::DIM, "Ask for a drawing. *show = see it again");
  say(screen::DIM, "Also: *theme *beep *setup *erase");
  prompt();
}

static void showSetup() {
  screen::showSetup(setupWifi, setupPassword, setupCanLeave);
  if (setupText.length() > 0) screen::setupStatus(setupText);
}

// ---------------------------------------------------------------- pictures

static void closePicture() {
  screen::closePicture(status);
  prompt();
}

// ---------------------------------------------------------------- telephone

static void hangUp() {
  net::cancel();
  painting = false;
  callSeconds = (millis() - connectedAt) / 1000;
  screen::showHungUp(callSeconds);
  state = HUNG_UP;
}

static void lineKey() {
  bool repeated = lineKeyAt != 0 && millis() - lineKeyAt < 1500;   // the Minitel may report it twice
  Serial.printf("Connexion/Fin, %lu ms after the last one\n", millis() - lineKeyAt);
  lineKeyAt = millis();
  if (repeated) return;
  screen::releaseLine();
  if (state == SETUP) return;
  if (state == HUNG_UP) {
    screen::beginDial(beepOn);
    state = DIALING;
  } else if (state != DIALING) {
    hangUp();
  }
}

static void startCall() {
  connectedAt = millis();
  startChat();
}

// ---------------------------------------------------------------- commands and keys

// Lines starting with * are for the terminal, not for the AI.
static void command(const String &text) {
  screen::endInput();
  typed.clear();
  if (text == "*help") {
    help();
    return;
  } else if (text == "*setup") {
    say(screen::DIM, "One moment...");
    net::openSetup();
  } else if (text == "*theme") {
    String list = "Themes:";
    for (int i = 0; i < themes::COUNT; i++) list += String(" ") + themes::ALL[i].id;
    say(screen::DIM, list);
    say(screen::DIM, "To change: *theme and the name");
  } else if (text.startsWith("*theme ")) {
    String id = text.substring(7);
    id.trim();
    if (themes::byId(id) != nullptr) {
      useTheme(id);
      settings::saveTheme(id);
      startChat();
      return;
    }
    say(screen::DIM, "No such theme. *theme shows all.");
  } else if (text == "*show") {
    if (havePicture) {
      screen::showPicture();
      state = PICTURE;
      return;
    }
    say(screen::DIM, "Nothing drawn yet. Ask for a drawing.");
  } else if (text == "*beep") {
    beepOn = !beepOn;
    settings::saveBeep(beepOn);
    if (beepOn) screen::beep();
    say(screen::DIM, beepOn ? "Sound is on." : "Sound is off.");
  } else if (text == "*erase yes") {
    say(screen::DIM, "Erasing everything...");
    net::eraseEverything();
  } else if (text == "*erase") {
    say(screen::DIM, "This deletes the WiFi password and the API key. To confirm: *erase yes");
  } else {
    say(screen::DIM, "Unknown command. *help shows all.");
  }
  prompt();
}

static void send() {
  String question = screen::toUtf8(typed);
  if (question.length() == 0) return;
  if (question[0] == '*') {
    question.toLowerCase();
    command(question);
    return;
  }
  screen::endInput();
  lastSent = typed;
  typed.clear();
  cleaner.reset();
  painting = false;
  sentAt = millis();
  screen::setStatus(status);
  net::ask(question, newChat, theme->personality);
  newChat = false;
  screen::beginWait();
  state = WAITING;
}

static void handleKey(unsigned long key) {
  if (key == 0) return;
  lastKey = millis();
  if (key == CONNEXION_FIN && !asleep) {
    lineKey();
    return;
  }
  if (state == SETUP) {
    if (key == SOMMAIRE && setupCanLeave) net::leaveSetup();
    return;
  }
  if (asleep) {                                  // the key that wakes the screen does nothing else
    asleep = false;
    if (key == CONNEXION_FIN) screen::releaseLine();
    if (state == HUNG_UP) screen::showHungUp(callSeconds);
    else screen::redraw(status);
    return;
  }
  if (state == HUNG_UP) return;
  if (state == DIALING) {                        // impatient
    startCall();
    return;
  }
  if (key == SOMMAIRE) {
    startChat();
    return;
  }
  if (state == DRAWING) return;
  if (state == PICTURE) {
    closePicture();
    return;
  }
  if (key == RETOUR) {
    if (state == IDLE && screen::pageBack()) screen::setStatus("SUITE = down");
    return;
  }
  if (screen::isPaging()) {
    if (key == SUITE) screen::pageForward();
    else screen::endPaging();
    if (!screen::isPaging()) screen::setStatus(status);
    if (key == SUITE) return;
  }
  switch (key) {
    case ENVOI:      if (state == IDLE) send(); return;
    case GUIDE:      if (state == IDLE) help(); return;
    case ANNULATION: typed.clear(); break;
    case CORRECTION: if (!typed.empty()) typed.pop_back(); break;
    default:
      if (!screen::isPrintable(key) || typed.size() >= screen::MAX_TYPED) return;
      typed.push_back((uint16_t) key);
  }
  if (state == IDLE) screen::showInput(typed);   // otherwise shown at the next prompt
}

static void showAnswer(const String &text) {
  if (text.length() == 0) return;
  if (state == WAITING) {
    screen::endWait();
    screen::beginText(screen::NORMAL);
    state = ANSWERING;
  }
  screen::addText(text);
}

static void endText() {
  showAnswer(cleaner.finish());
  if (state == WAITING) screen::endWait();
  if (state == ANSWERING) screen::endText();
}

// The text is over, now the painter is thinking.
static void waitForPicture() {
  endText();
  drawing::begin();
  havePicture = false;
  painting = true;
  screen::setStatus("DESSIN...");
  screen::beginWait();
  state = WAITING;
}

static void showShapes(const char *svg) {
  if (drawing::feed(svg) == 0) return;
  if (state == WAITING) {
    screen::endWait();
    screen::beginPicture();
    state = DRAWING;
  }
  havePicture = true;
  screen::updatePicture();
}

static void endAnswer(bool failed, const String &error) {
  if (beepOn && millis() - sentAt > LONG_ANSWER) screen::beep();
  if (painting) {
    painting = false;
    if (state == DRAWING && !failed) {
      screen::endPicture();
      state = PICTURE;
      return;
    }
    if (state == DRAWING) screen::closePicture(status);
    else screen::endWait();
    screen::setStatus(status);
    if (!failed) say(screen::DIM, "(empty drawing)");
  } else {
    endText();
    if (state == WAITING && !failed) say(screen::DIM, "(empty answer)");
  }
  if (failed) {
    say(screen::BRIGHT, "! " + error);
    if (typed.empty()) typed = lastSent;
  } else if (screen::textOverflowed()) {
    screen::setStatus("RETOUR = page up");
  }
  prompt();
}

static void handleEvent(const net::Event &event) {
  switch (event.type) {
    case net::STATUS:
      status = event.text;
      if (!asleep && !screen::isPaging()) screen::setStatus(status);
      break;
    case net::SETUP: {
      String text = event.text;                  // "1", WiFi name, password
      int a = text.indexOf('\n'), b = text.lastIndexOf('\n');
      setupCanLeave = text[0] == '1';
      setupWifi = text.substring(a + 1, b);
      setupPassword = text.substring(b + 1);
      setupText = "";
      state = SETUP;
      asleep = false;
      showSetup();
      break;
    }
    case net::SETUP_STATUS:
      setupText = event.text;
      if (state == SETUP) screen::setupStatus(setupText);
      break;
    case net::SETUP_DONE:
      useTheme(event.text);
      startCall();
      break;
    case net::TEXT:
      showAnswer(cleaner.feed(event.text));
      break;
    case net::PAINTING:
      waitForPicture();
      break;
    case net::SVG:
      showShapes(event.text);
      break;
    case net::DONE:
    case net::FAILED:
      endAnswer(event.type == net::FAILED, event.text);
      lastKey = millis();
      break;
  }
}

static void findMinitel() {
  Serial.println("Looking for the Minitel...");
  linked = screen::connect();
  if (!linked) {
    Serial.println("No answer. Is it switched on? Trying again.");
    return;
  }
  lastKey = lastCheck = millis();
  asleep = false;
  if (!started || state == DIALING) startCall();
  else if (state == IDLE) screen::redraw(status);
  else if (state == SETUP) showSetup();
  else if (state == PICTURE) screen::showPicture();
  else if (state == HUNG_UP) screen::showHungUp(callSeconds);
  started = true;
}

// Notices when the Minitel was switched off. Asked only while nobody is typing,
// because a key pressed at that very moment would get lost.
static void checkMinitel() {
  unsigned long now = millis();
  bool quiet = state == IDLE || state == SETUP || state == PICTURE || state == HUNG_UP;
  if (!quiet || now - lastKey < 3000 || now - lastCheck < CHECK_EVERY) return;
  if (!screen::isAlive() && !screen::isAlive()) {
    Serial.println("The Minitel is gone.");
    linked = false;
  }
  lastCheck = millis();
}

void setup() {
  Serial.begin(115200);
  delay(300);
  Serial.println("\n3615");
  useTheme(settings::loadTheme());
  beepOn = settings::loadBeep();
  net::begin();
}

void loop() {
  if (Serial.available() > 0) {
    char c = Serial.read();
    if (c == 'M' || c == 'm') linked = false;
  }
  if (!linked) {
    findMinitel();
    return;
  }
  handleKey(screen::readKey());
  net::Event event;
  if (net::poll(event)) handleEvent(event);
  if (state == WAITING) screen::animateWait();
  if (state == DIALING && !screen::animateDial()) startCall();
  if ((state == IDLE || state == PICTURE || state == HUNG_UP) && !asleep && millis() - lastKey > SLEEP_AFTER) {
    if (state == PICTURE) closePicture();
    asleep = true;
    screen::beginSleep();
  }
  if (asleep) screen::animateSleep();
  checkMinitel();
}
