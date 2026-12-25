// At 4800 baud only about 480 characters per second reach the Minitel, so every step
// must stay small: a character somewhere on the screen takes 7 bytes.
#include "effects.h"

namespace effects {

static unsigned long last = 0;

static bool due(unsigned long pause) {
  if (millis() - last < pause) return false;
  last = millis();
  return true;
}

// x from 0, blocks from the top left to the bottom right
static void cell(Minitel &minitel, int x, int row, byte color, byte blocks) {
  minitel.newXY(x + 1, row);
  minitel.graphicMode();
  minitel.attributs(color);
  minitel.graphic(blocks);
}

// ---------------------------------------------------------------- something flying by

struct Shape { byte colors[4], blocks[4]; };       // the first cell wipes out the trail
static const Shape GUST = {{CARACTERE_NOIR, CARACTERE_ROUGE, CARACTERE_CYAN, CARACTERE_BLANC},
                           {0, 0b001100, 0b001100, 0b001100}};
static const Shape ROCKET = {{CARACTERE_NOIR, CARACTERE_ROUGE, CARACTERE_CYAN, CARACTERE_BLANC},
                             {0, 0b000100, 0b001100, 0b101110}};
static int at = 0;

static void fly(Minitel &minitel, const Shape &shape, int row, int width) {
  int first = at - 3;
  minitel.newXY(first > 0 ? first + 1 : 1, row);
  minitel.graphicMode();
  for (int i = 0; i < 4; i++) {
    int x = first + i;
    if (x < 0 || x >= width) continue;
    minitel.attributs(shape.colors[i]);
    minitel.graphic(shape.blocks[i]);
  }
  if (++at > width + 3) at = 0;
}

// ---------------------------------------------------------------- sparks that light up and fade

static const int SPARKS_COUNT = 4;
struct Spark { int x, row, age; };
static Spark sparks[SPARKS_COUNT];
static int turn = 0;

// Every spark has its own part of the area, so they never meet.
static void sparkle(Minitel &minitel, bool wholeScreen, int row) {
  static const byte colors[] = {CARACTERE_ROUGE, CARACTERE_CYAN, CARACTERE_BLANC, CARACTERE_CYAN,
                                CARACTERE_ROUGE, CARACTERE_NOIR};
  Spark &spark = sparks[turn];
  if (spark.age < 0) {                              // still dark
    spark.age++;
  } else {
    if (spark.age == 0) {
      spark.x = wholeScreen ? random(0, 40) : turn * 4 + random(0, 4);
      spark.row = wholeScreen ? 1 + turn * 6 + random(0, 6) : row;
    }
    cell(minitel, spark.x, spark.row, colors[spark.age],
         spark.age == 5 ? 0 : spark.age == 2 ? 0b001100 : 0b001000);
    if (++spark.age > 5) spark.age = wholeScreen ? -(int) random(2, 9) : 0;
  }
  turn = (turn + 1) % SPARKS_COUNT;
}

// ---------------------------------------------------------------- stars drifting past

static const int STARS_COUNT = 12;
struct Star { int x, row, line, speed; };          // x in half characters, one star per two rows
static Star stars[STARS_COUNT];

static void placeStar(int i, int x) {
  stars[i] = {x, 1 + i * 2 + (int) random(0, 2), (int) random(0, 3), (int) random(1, 3)};
}

static void drift(Minitel &minitel) {
  Star &star = stars[turn];
  int before = star.x / 2;
  star.x -= star.speed;
  if (star.x < 0) {
    cell(minitel, before, star.row, CARACTERE_NOIR, 0);
    placeStar(turn, 79);
  } else {
    byte blocks = 0b100000 >> (star.line * 2 + star.x % 2);
    cell(minitel, star.x / 2, star.row, star.speed == 2 ? CARACTERE_BLANC : CARACTERE_CYAN, blocks);
    if (star.x / 2 != before) minitel.graphic(0);   // the cell it came from is the next one
  }
  turn = (turn + 1) % STARS_COUNT;
}

// ---------------------------------------------------------------- what the themes use

static void begin() {
  at = turn = 0;
  last = millis();
}

void beginWait() {
  begin();
  for (int i = 0; i < SPARKS_COUNT; i++) sparks[i] = {0, 0, -i};
}

void beginSleep() {
  begin();
  for (int i = 0; i < SPARKS_COUNT; i++) sparks[i] = {0, 0, -i * 2};
  for (int i = 0; i < STARS_COUNT; i++) placeStar(i, random(2, 80));
}

void wait(Minitel &minitel, Motion motion, int row) {
  if (!due(motion == SPARKS ? 60 : 120)) return;
  if (motion == SPARKS) sparkle(minitel, false, row);
  else fly(minitel, motion == FLIGHT ? ROCKET : GUST, row, WAIT_WIDTH);
}

void sleep(Minitel &minitel, Motion motion) {
  static int gustRow = 2;
  switch (motion) {
    case WIND:                                      // a gust now and then
      if (!due(at == 0 ? 4000 : 90)) return;
      if (at == 0) gustRow = random(2, 24);
      fly(minitel, GUST, gustRow, 40);
      break;
    case SPARKS:
      if (due(120)) sparkle(minitel, true, 0);
      break;
    case FLIGHT:
      if (due(60)) drift(minitel);
      break;
  }
}

}  // namespace effects
