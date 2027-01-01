#include "screen.h"
#include <Minitel1B_Hard.h>
#include "dial.h"
#include "drawing.h"
#include "effects.h"
#include <deque>
#include <qrcode.h>

namespace screen {

static const int PIN_RX = 16;   // from Minitel TX, DIN pin 3
static const int PIN_TX = 17;   // to Minitel RX, DIN pin 1

static Minitel minitel(Serial2, PIN_RX, PIN_TX);

static const Theme *theme = &themes::ALL[0];

static int row = CHAT_BOTTOM;             // chat row in use
static bool rowUsed = false;              // something is written on it
static byte color = CARACTERE_BLANC;

static enum { NOTHING, WRITING, WAITING, TYPING, PAGING, SLEEPING, FULL_SCREEN } mode = NOTHING;
static int col = 0;                       // characters already on the row (WRITING)
static int atRow = 0, atCol = 0;          // cursor position, 1-based (TYPING)

// Copy of the chat rows, for paging and redrawing. The last one is on screen row "row".
struct LogRow {
  String text;
  byte color;
};
static std::deque<LogRow> chatLog;
static const size_t MAX_LOG = 150;
static const int PAGE = CHAT_BOTTOM - CHAT_TOP + 1;

static int linkSpeed = 4800;

// ---------------------------------------------------------------- link

bool connect() {
  // The pins given to the library's global constructor are lost, so set them here.
  Serial2.begin(1200, SERIAL_7E1, PIN_RX, PIN_TX);
  int speed = minitel.searchSpeed(6000);
  if (speed < 0) return false;
  if (speed != 4800 && minitel.changeSpeed(4800) != 4800) {
    speed = minitel.searchSpeed(6000);
    if (speed < 0) return false;
    Serial.printf("4800 baud not confirmed, staying at %d.\n", speed);
  } else {
    Serial.println("Minitel connected at 4800 baud.");
  }
  linkSpeed = speed < 4800 ? minitel.currentSpeed() : speed;
  minitel.modeVideotex();
  minitel.pageMode();
  minitel.echo(false);
  minitel.smallMode();
  while (Serial2.available() > 0) Serial2.read();
  return true;
}

bool isAlive() { return minitel.currentSpeed() == linkSpeed; }

unsigned long readKey() { return minitel.getKeyCode(); }

void beep() { minitel.bip(); }

// The key Connexion/Fin makes the Minitel look for a modem for 40 seconds. This stops it.
void releaseLine() {
  byte answer = minitel.connexion(false);
  Serial.printf("Telephone line released, answer %02X\n", answer);
}

bool isPrintable(unsigned long key) {
  if (key < 32 || key == 0x7F || key == '^' || key == '`' || key > 0xFFFF) return false;
  return minitel.getString(key).length() > 0;
}

String toUtf8(const std::vector<uint16_t> &text) {
  String out;
  for (uint16_t c : text) out += minitel.getString(c);
  return out;
}

// ---------------------------------------------------------------- art and title

void setTheme(const Theme &newTheme) { theme = &newTheme; }

static void clearScreen() {
  minitel.noCursor();
  minitel.newScreen();
}

static void drawTitle(const String &status) {
  String bar = String(" 3615 ") + theme->title;
  while (bar.length() + status.length() < 39) bar += ' ';
  bar += status;
  bar += ' ';
  minitel.newXY(1, TITLE_ROW);
  minitel.attributs(CARACTERE_BLANC);
  minitel.attributs(INVERSION_FOND);
  minitel.print(bar);
  minitel.newXY(1, CHAT_BOTTOM);          // resets the inverted background
}

void setStatus(const String &status) {
  if (mode == SLEEPING || mode == FULL_SCREEN) return;
  minitel.noCursor();
  drawTitle(status);
  if (mode == WRITING) minitel.newXY(col + 1, row);
  if (mode == TYPING) minitel.newXY(atCol, atRow);
  minitel.attributs(color);
  if (mode == TYPING) minitel.cursor();
}

static void drawFrame(const String &status) {
  clearScreen();
  Serial2.write(theme->art, theme->artSize);
  drawTitle(status);
}

void drawAll(const String &status) {
  drawFrame(status);
  chatLog.clear();
  row = CHAT_BOTTOM;
  rowUsed = false;
  mode = NOTHING;
}

// ---------------------------------------------------------------- chat rows

// Moves the chat area up by one row. The art and title bar stay in place.
static void scroll() {
  minitel.newXY(1, CHAT_TOP);
  minitel.deleteLines(1);
}

static void startRow() {
  minitel.newXY(1, row);
  minitel.attributs(color);
}

static void nextRow() {
  if (rowUsed) {
    if (row < CHAT_BOTTOM) row++;
    else scroll();
  }
  if (rowUsed || chatLog.empty()) chatLog.push_back(LogRow());
  if (chatLog.size() > MAX_LOG) chatLog.pop_front();
  chatLog.back() = {"", color};
  rowUsed = false;
  startRow();
}

// ---------------------------------------------------------------- wrapped text

static String word;        // word being collected
static int wordLen = 0;    // its length in characters
static bool space = false; // a space is due before the next word
static int textRows = 0;   // rows of the current text

void beginText(Shade shade) {
  color = shade == BRIGHT ? CARACTERE_BLANC : shade == NORMAL ? CARACTERE_CYAN : CARACTERE_VERT;
  minitel.noCursor();
  nextRow();
  mode = WRITING;
  textRows = 1;
  word = "";
  wordLen = col = 0;
  space = false;
}

static void flushWord() {
  if (wordLen == 0) return;
  if (col > 0 && col + (space ? 1 : 0) + wordLen > LINE_WIDTH) {
    nextRow();
    textRows++;
    col = 0;
    space = false;
  }
  if (space && col > 0) { word = " " + word; col++; }
  minitel.print(word);
  chatLog.back().text += word;
  rowUsed = true;
  col += wordLen;
  word = "";
  wordLen = 0;
  space = false;
}

void addText(const String &utf8) {
  for (unsigned int i = 0; i < utf8.length(); i++) {
    char c = utf8[i];
    if (c == '\n') {
      flushWord();
      rowUsed = true;       // an empty line also takes a row
      nextRow();
      textRows++;
      col = 0;
      space = false;
    } else if (c == ' ') {
      flushWord();
      space = true;
    } else {
      bool startsCharacter = ((uint8_t) c & 0xC0) != 0x80;
      if (startsCharacter && wordLen == LINE_WIDTH) flushWord();   // very long word
      word += c;
      if (startsCharacter) wordLen++;
    }
  }
}

void endText() {
  flushWord();
  mode = NOTHING;
}

bool textOverflowed() { return textRows >= PAGE; }      // the prompt needs a row too

// ---------------------------------------------------------------- waiting

void beginWait() {
  minitel.noCursor();
  color = CARACTERE_BLANC;
  nextRow();
  mode = WAITING;
  effects::beginWait();
}

void animateWait() {
  if (mode == WAITING) effects::wait(minitel, theme->motion, row);
}

void endWait() {
  minitel.newXY(1, row);
  minitel.clearLineFromCursor();
  mode = NOTHING;
}

// ---------------------------------------------------------------- input line

typedef std::vector<uint16_t> Line;

static std::vector<Line> shown;     // what the Minitel displays now
static int inputTop = CHAT_BOTTOM;  // row of the first input line
static size_t inputLog = 0;         // its place in chatLog

static std::vector<Line> layout(const Line &text) {
  const size_t width = LINE_WIDTH - 2;        // after "> "
  std::vector<Line> lines;
  size_t start = 0;
  while (true) {
    size_t end = text.size(), next = end;
    bool last = end - start <= width;
    if (!last) {
      end = next = start + width;
      for (size_t i = start + width; i > start; i--) {
        if (text[i] == ' ') { end = i; next = i + 1; break; }
      }
    }
    Line line = {(uint16_t) (lines.empty() ? '>' : ' '), ' '};
    line.insert(line.end(), text.begin() + start, text.begin() + end);
    lines.push_back(line);
    if (last) return lines;
    start = next;
  }
}

static String lineText(const Line &line) {
  String out;
  for (uint16_t c : line) out += minitel.getString(c);
  return out;
}

static void moveTo(int r, int c) {
  if (r == atRow && c == atCol) return;
  minitel.moveCursorXY(c, r);                 // keeps the current shade
  atRow = r;
  atCol = c;
}

void beginInput(const Line &text) {
  color = CARACTERE_BLANC;
  nextRow();
  inputTop = row;
  inputLog = chatLog.size() - 1;
  atRow = row;
  atCol = 1;
  shown.clear();
  mode = TYPING;
  showInput(text);
  minitel.cursor();
}

void showInput(const Line &text) {
  std::vector<Line> lines = layout(text);

  while (inputTop + (int) lines.size() - 1 > CHAT_BOTTOM) {
    scroll();
    minitel.attributs(color);
    inputTop--;
    atRow = 0;                                // cursor position no longer known
  }
  while (shown.size() < lines.size()) shown.push_back(Line());

  for (size_t r = 0; r < shown.size(); r++) {
    static const Line empty;
    const Line &now = r < lines.size() ? lines[r] : empty;
    Line &old = shown[r];
    size_t same = 0;
    while (same < now.size() && same < old.size() && now[same] == old[same]) same++;
    if (same == now.size() && same == old.size()) continue;
    moveTo(inputTop + r, same + 1);
    String tail;
    for (size_t i = same; i < now.size(); i++) tail += minitel.getString(now[i]);
    minitel.print(tail);
    atCol = now.size() + 1;
    if (old.size() > now.size()) minitel.clearLineFromCursor();
    old = now;
  }
  chatLog.resize(inputLog);
  for (const Line &line : lines) chatLog.push_back({lineText(line), color});
  row = inputTop + lines.size() - 1;
  rowUsed = true;
  moveTo(row, lines.back().size() + 1);
}

void endInput() {
  minitel.noCursor();
  mode = NOTHING;
}

// ---------------------------------------------------------------- paging

static int pageOffset = 0;          // rows between the end of the chat and the bottom row

// Draws the chat area so that it ends "offset" rows before the end of the log.
static void drawRows(int offset) {
  int index = (int) chatLog.size() - offset - PAGE;
  for (int r = CHAT_TOP; r <= CHAT_BOTTOM; r++, index++) {
    minitel.newXY(1, r);
    if (index >= 0) {
      minitel.attributs(chatLog[index].color);
      minitel.print(chatLog[index].text);
    }
    minitel.clearLineFromCursor();
  }
}

// Back to the input line, which now ends on the bottom row.
static void showLive() {
  minitel.noCursor();
  drawRows(0);
  pageOffset = 0;
  row = CHAT_BOTTOM;
  rowUsed = true;
  shown.resize(chatLog.size() - inputLog);
  inputTop = CHAT_BOTTOM - (int) shown.size() + 1;
  color = CARACTERE_BLANC;
  minitel.attributs(color);
  mode = TYPING;
  atRow = 0;
  moveTo(row, shown.back().size() + 1);
  minitel.cursor();
}

bool isPaging() { return mode == PAGING; }

bool pageBack() {
  int furthest = (int) chatLog.size() - PAGE;
  if ((mode != TYPING && mode != PAGING) || pageOffset >= furthest) return false;
  minitel.noCursor();
  mode = PAGING;
  pageOffset = min(pageOffset + PAGE - 1, furthest);     // one row stays visible
  drawRows(pageOffset);
  return true;
}

void pageForward() {
  if (mode != PAGING) return;
  pageOffset -= PAGE - 1;
  if (pageOffset <= 0) showLive();
  else drawRows(pageOffset);
}

void endPaging() {
  if (mode == PAGING) showLive();
}

void redraw(const String &status) {
  drawFrame(status);
  showLive();
}

// ---------------------------------------------------------------- pictures

static drawing::Cell painted[drawing::ROWS][drawing::COLUMNS];   // what the Minitel shows

// Sends the cells that changed, or all. Same method as tools/make_art.py.
static void paint(bool all) {
  static const byte CODE[] = {0, 4, 1, 5, 2, 6, 3, 7};           // shade to colour number
  for (int r = 0; r < drawing::ROWS; r++) {
    int cursor = -1, ink = 7, paper = 0;                         // column the cursor is at
    int last = -1, run = 0;                                      // character sent last, repeats due
    auto flush = [&]() {
      if (run > 2) minitel.repeat(run);
      else for (int i = 0; i < run; i++) Serial2.write((uint8_t) last);
      run = 0;
    };
    for (int c = 0; c < drawing::COLUMNS; c++) {
      drawing::Cell cell = drawing::cell(c, r);
      if (!all && cell == painted[r][c]) continue;
      painted[r][c] = cell;
      if (cursor != c) {
        flush();
        minitel.newXY(c + 1, r + 1);
        minitel.graphicMode();
        ink = 7;
        paper = 0;
        last = -1;
      }
      cursor = c + 1;

      int newInk = ink, newPaper = paper;
      byte blocks = cell.blocks;
      if (cell.ink == cell.paper || blocks == 0) {               // one shade
        blocks = cell.paper == paper ? 0 : 0b111111;
        if (blocks != 0) newInk = cell.paper;
      } else if (cell.ink == paper) {
        newInk = cell.paper;
        blocks = ~blocks & 0b111111;
      } else {
        newInk = cell.ink;
        newPaper = cell.paper;
      }
      int character = 0x20 | (blocks >> 5 & 1) | (blocks >> 3 & 2) | (blocks >> 1 & 4) |
                      (blocks << 1 & 8) | (blocks << 3 & 16) | (blocks << 6 & 64);
      if (character == 0x7F) character = 0x5F;
      if (newInk == ink && newPaper == paper && character == last) { run++; continue; }
      flush();
      if (newInk != ink) minitel.attributs(0x40 + CODE[newInk]);
      if (newPaper != paper) minitel.attributs(0x50 + CODE[newPaper]);
      ink = newInk;
      paper = newPaper;
      last = character;
      Serial2.write((uint8_t) character);
    }
    flush();
  }
}

static void pictureNote(const String &text) {
  minitel.newXY(1, 24);
  minitel.attributs(CARACTERE_VERT);
  minitel.print(text);
  minitel.clearLineFromCursor();
}

void beginPicture() {
  clearScreen();
  mode = FULL_SCREEN;
  for (auto &line : painted) for (auto &cell : line) cell = {0, 0, 0};
  pictureNote("SOMMAIRE = stop");
}

void updatePicture() { paint(false); }

void endPicture() { pictureNote("Any key = back to the chat"); }

void showPicture() {
  clearScreen();
  mode = FULL_SCREEN;
  paint(true);
  endPicture();
}

void closePicture(const String &status) {
  drawFrame(status);
  drawRows(0);
  row = CHAT_BOTTOM;
  rowUsed = !chatLog.empty() && chatLog.back().text.length() > 0;
  mode = NOTHING;
}

// ---------------------------------------------------------------- telephone

void beginDial(bool sound) {
  clearScreen();
  mode = FULL_SCREEN;
  dial::begin(minitel, theme->title, sound);
}

bool animateDial() { return dial::animate(minitel); }

void showHungUp(unsigned long seconds) {
  clearScreen();
  mode = FULL_SCREEN;
  dial::showEnd(minitel, theme->title, seconds);
}

// ---------------------------------------------------------------- setup

static const int QR_COLUMN = 21, QR_ROW = 5, QR_COLUMNS = 19, QR_ROWS = 13;

// Black on white, one block per QR module.
static void drawQr(esp_qrcode_handle_t qr) {
  int size = esp_qrcode_get_size(qr);
  int marginX = (QR_COLUMNS * 2 - size) / 2, marginY = (QR_ROWS * 3 - size) / 2;
  if (marginX < 2 || marginY < 2) return;            // does not fit, the text is enough
  for (int r = 0; r < QR_ROWS; r++) {
    minitel.newXY(QR_COLUMN, QR_ROW + r);
    minitel.graphicMode();
    minitel.attributs(CARACTERE_NOIR);
    minitel.attributs(FOND_BLANC);
    for (int c = 0; c < QR_COLUMNS; c++) {
      byte blocks = 0;
      for (int i = 0; i < 6; i++) {
        int x = c * 2 + i % 2 - marginX, y = r * 3 + i / 2 - marginY;
        bool dark = x >= 0 && y >= 0 && x < size && y < size && esp_qrcode_get_module(qr, x, y);
        blocks = (blocks << 1) | dark;
      }
      minitel.graphic(blocks);
    }
  }
}

static void putText(int x, int y, const String &text, byte shade = CARACTERE_BLANC) {
  minitel.newXY(x, y);
  minitel.attributs(shade);
  minitel.print(text);
}

void showSetup(const String &wifi, const String &password, bool canLeave) {
  clearScreen();
  mode = FULL_SCREEN;
  minitel.attributs(INVERSION_FOND);
  minitel.print(" 3615 MINITEL                    SETUP ");
  putText(1, 3, "1. Join this WiFi with your phone:");
  putText(4, 6, "Name", CARACTERE_CYAN);
  putText(4, 7, wifi);
  putText(4, 9, "Password", CARACTERE_CYAN);
  putText(4, 10, password);
  putText(4, 13, "Or scan this", CARACTERE_CYAN);
  putText(4, 14, "with the camera", CARACTERE_CYAN);
  putText(1, 19, "2. If no page opens, go to");
  putText(4, 20, "http://192.168.4.1");
  if (canLeave) putText(1, 24, "SOMMAIRE = back to the chat", CARACTERE_CYAN);

  esp_qrcode_config_t config = ESP_QRCODE_CONFIG_DEFAULT();
  config.display_func = drawQr;
  config.qrcode_ecc_level = ESP_QRCODE_ECC_LOW;
  String text = "WIFI:T:WPA;S:" + wifi + ";P:" + password + ";;";
  esp_qrcode_generate(&config, text.c_str());
}

void setupStatus(const String &text) {
  unsigned int cut = text.length();
  if (cut > (unsigned) LINE_WIDTH) {
    cut = LINE_WIDTH;
    while (cut > 0 && text[cut] != ' ') cut--;
    if (cut == 0) cut = LINE_WIDTH;
  }
  String parts[2] = {text.substring(0, cut), text.substring(cut < text.length() && text[cut] == ' ' ? cut + 1 : cut)};
  for (int i = 0; i < 2; i++) {
    putText(1, 22 + i, parts[i].substring(0, LINE_WIDTH));
    minitel.clearLineFromCursor();
  }
}

// ---------------------------------------------------------------- sleep

void beginSleep() {
  clearScreen();
  mode = SLEEPING;
  effects::beginSleep();
}

void animateSleep() {
  if (mode == SLEEPING) effects::sleep(minitel, theme->motion);
}

}  // namespace screen
