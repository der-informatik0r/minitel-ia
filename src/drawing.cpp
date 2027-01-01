#include "drawing.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>

namespace drawing {

static const int WIDTH = COLUMNS * 2, HEIGHT = ROWS * 3;
static const int MAX_POINTS = 60;
static const unsigned int MAX_TAG = 1500;

static float originX, originY, scaleX, scaleY;   // from the viewBox to blocks
static String tag;                               // being received
static bool inTag;

static uint8_t canvas[HEIGHT][WIDTH];
static uint8_t layers[HEIGHT][WIDTH];          // which command painted the block
static uint8_t layer = 0;

void begin() {
  memset(canvas, 0, sizeof(canvas));
  memset(layers, 0, sizeof(layers));
  layer = 0;
  originX = originY = 0;
  scaleX = WIDTH / 100.0f;
  scaleY = HEIGHT / 70.0f;
  tag = "";
  inTag = false;
}

static void dot(int x, int y, int shade) {
  if (x < 0 || x >= WIDTH || y < 0 || y >= HEIGHT) return;
  canvas[y][x] = shade;
  layers[y][x] = layer;
}

// ---------------------------------------------------------------- shapes, in blocks

// From x1 up to but not including x2, at least one block.
static void rect(int shade, float x1, float y1, float x2, float y2) {
  int left = max(0L, lroundf(x1)), top = max(0L, lroundf(y1));
  int right = min((long) WIDTH, max(lroundf(x1) + 1, lroundf(x2)));
  int bottom = min((long) HEIGHT, max(lroundf(y1) + 1, lroundf(y2)));
  for (int y = top; y < bottom; y++)
    for (int x = left; x < right; x++) dot(x, y, shade);
}

static void ellipse(int shade, float cx, float cy, float rx, float ry) {
  rx = max(rx, 0.5f);
  ry = max(ry, 0.5f);
  for (int y = 0; y < HEIGHT; y++) {
    float dy = (y + 0.5f - cy) / ry;
    if (dy * dy > 1) continue;
    float half = rx * sqrtf(1 - dy * dy);
    for (int x = 0; x < WIDTH; x++) if (fabsf(x + 0.5f - cx) <= half) dot(x, y, shade);
  }
  dot(floorf(cx), floorf(cy), shade);          // never invisible
}

static void line(int shade, float x1, float y1, float x2, float y2) {
  int steps = ceilf(max(fabsf(x2 - x1), fabsf(y2 - y1)));
  for (int i = 0; i <= steps; i++) {
    float t = steps == 0 ? 0 : (float) i / steps;
    dot(floorf(x1 + (x2 - x1) * t), floorf(y1 + (y2 - y1) * t), shade);
  }
}

static void polygon(int shade, const float *points, int count) {
  for (int y = 0; y < HEIGHT; y++) {
    for (int x = 0; x < WIDTH; x++) {
      float px = x + 0.5f, py = y + 0.5f;
      bool in = false;
      for (int i = 0, j = count - 1; i < count; j = i++) {
        float xi = points[i * 2], yi = points[i * 2 + 1], xj = points[j * 2], yj = points[j * 2 + 1];
        if ((yi > py) != (yj > py) && px < (xj - xi) * (py - yi) / (yj - yi) + xi) in = !in;
      }
      if (in) dot(x, y, shade);
    }
  }
}

// A line with a width, given in blocks.
static void thickLine(int shade, float x1, float y1, float x2, float y2, float width) {
  float length = hypotf(x2 - x1, y2 - y1);
  if (width >= 1.5f && length > 0) {
    float dx = (y2 - y1) / length * width / 2, dy = (x1 - x2) / length * width / 2;
    float corners[] = {x1 + dx, y1 + dy, x2 + dx, y2 + dy, x2 - dx, y2 - dy, x1 - dx, y1 - dy};
    polygon(shade, corners, 4);
  }
  line(shade, x1, y1, x2, y2);
}

// ---------------------------------------------------------------- SVG

static bool nextNumber(const char *&p, float &number) {
  while (*p != 0 && !isdigit((uint8_t) *p) && !((*p == '-' || *p == '.') && isdigit((uint8_t) p[1]))) p++;
  if (*p == 0) return false;
  char *end;
  number = constrain(strtof(p, &end), -10000.0f, 10000.0f);
  if (end == p) return false;
  p = end;
  return true;
}

// The value of an attribute in the current tag, or "".
static String attribute(const char *name) {
  unsigned int size = strlen(name);
  for (const char *p = tag.c_str(); (p = strstr(p, name)) != nullptr; p += size) {
    if (p == tag.c_str() || !isspace((uint8_t) p[-1])) continue;      // "x" is also in "rx"
    const char *q = p + size;
    while (isspace((uint8_t) *q)) q++;
    if (*q++ != '=') continue;
    while (isspace((uint8_t) *q)) q++;
    char quote = *q;
    if (quote != '"' && quote != '\'') continue;
    const char *end = strchr(++q, quote);
    if (end == nullptr) return "";
    return tag.substring(q - tag.c_str(), end - tag.c_str());
  }
  return "";
}

static float number(const char *name, float otherwise = 0) {
  String text = attribute(name);
  const char *p = text.c_str();
  float value;
  return nextNumber(p, value) ? value : otherwise;
}

// A colour becomes a shade by its brightness. -1: nothing is painted.
static int shadeOf(String color, int otherwise) {
  color.trim();
  color.toLowerCase();
  if (color.length() == 0) return otherwise;
  if (color == "none" || color == "transparent") return -1;
  int r, g, b;
  if (color[0] == '#' && color.length() >= 7) {
    long v = strtol(color.substring(1, 7).c_str(), nullptr, 16);
    r = v >> 16; g = v >> 8 & 255; b = v & 255;
  } else if (color[0] == '#' && color.length() >= 4) {
    long v = strtol(color.substring(1, 4).c_str(), nullptr, 16);
    r = (v >> 8) * 17; g = (v >> 4 & 15) * 17; b = (v & 15) * 17;
  } else if (color == "white") {
    return 7;
  } else {
    return color == "black" ? 0 : color == "gray" || color == "grey" ? 4 : otherwise;
  }
  return constrain((int) lroundf((0.3f * r + 0.59f * g + 0.11f * b) * 7 / 255), 0, 7);
}

static float toX(float x) { return (x - originX) * scaleX; }
static float toY(float y) { return (y - originY) * scaleY; }

// Draws the shape in "tag". Returns false when there was nothing to draw.
static bool drawTag() {
  char name[12] = "";
  const char *p = tag.c_str();
  for (unsigned int i = 0; isalpha((uint8_t) *p); p++) if (i < sizeof(name) - 1) name[i++] = *p;

  if (!strcmp(name, "svg")) {
    String box = attribute("viewBox");
    const char *q = box.c_str();
    float x, y, w, h;
    if (nextNumber(q, x) && nextNumber(q, y) && nextNumber(q, w) && nextNumber(q, h) && w > 0 && h > 0) {
      originX = x;
      originY = y;
      scaleX = WIDTH / w;
      scaleY = HEIGHT / h;
    }
    return false;
  }

  String fillText = attribute("fill");
  int fill = shadeOf(fillText, 0), stroke = shadeOf(attribute("stroke"), -1);
  float width = number("stroke-width", 1) * scaleX;
  if (layer < 255) layer++;

  if (!strcmp(name, "rect")) {
    if (fill < 0) return false;
    float x = number("x"), y = number("y");
    rect(fill, toX(x), toY(y), toX(x + number("width")), toY(y + number("height")));
  } else if (!strcmp(name, "circle") || !strcmp(name, "ellipse")) {
    if (fill < 0) return false;
    float r = number("r");
    ellipse(fill, toX(number("cx")), toY(number("cy")), number("rx", r) * scaleX, number("ry", r) * scaleY);
  } else if (!strcmp(name, "line")) {
    if (stroke < 0) stroke = fill;
    if (stroke < 0) return false;
    thickLine(stroke, toX(number("x1")), toY(number("y1")), toX(number("x2")), toY(number("y2")), width);
  } else if (!strcmp(name, "polygon") || !strcmp(name, "polyline")) {
    static float points[MAX_POINTS * 2];
    String text = attribute("points");
    const char *q = text.c_str();
    int count = 0;
    float x, y;
    while (count < MAX_POINTS && nextNumber(q, x) && nextNumber(q, y)) {
      points[count * 2] = toX(x);
      points[count * 2 + 1] = toY(y);
      count++;
    }
    if (count < 2) return false;
    bool open = !strcmp(name, "polyline");
    if (open && stroke >= 0 && fillText.length() == 0) fill = -1;       // meant as a line
    if (fill >= 0) polygon(fill, points, count);
    if (stroke >= 0) {
      for (int i = 0; i + (open ? 1 : 0) < count; i++) {
        const float *a = points + i * 2, *b = points + (i + 1) % count * 2;
        thickLine(stroke, a[0], a[1], b[0], b[1], width);
      }
    }
    if (fill < 0 && stroke < 0) return false;
  } else {
    return false;
  }
  return true;
}

int feed(const char *svg) {
  int shapes = 0;
  for (; *svg != 0; svg++) {
    if (*svg == '<') {
      tag = "";
      inTag = true;
    } else if (*svg == '>' && inTag) {
      if (drawTag()) shapes++;
      inTag = false;
    } else if (inTag) {
      if (tag.length() < MAX_TAG) tag += *svg;
      else inTag = false;
    }
  }
  return shapes;
}

// ---------------------------------------------------------------- blocks to characters

Cell cell(int column, int row) {
  uint8_t v[6];
  bool used[8] = {};
  int newest = 0;
  for (int i = 0; i < 6; i++) {
    v[i] = canvas[row * 3 + i / 2][column * 2 + i % 2];
    used[v[i]] = true;
    if (layers[row * 3 + i / 2][column * 2 + i % 2] >=
        layers[row * 3 + newest / 2][column * 2 + newest % 2]) newest = i;
  }
  // The pair of shades that comes closest to all six blocks. The newest shape is always
  // in it, because small details are drawn last.
  Cell best = {v[0], v[0], 0};
  int bestError = 1000;
  for (uint8_t dark = 0; dark < 8; dark++) {
    for (uint8_t light = dark; light < 8; light++) {
      if (!used[dark] || !used[light] || (dark != v[newest] && light != v[newest])) continue;
      int error = 0;
      uint8_t blocks = 0;
      for (int i = 0; i < 6; i++) {
        int a = abs(v[i] - dark), b = abs(v[i] - light);
        error += min(a, b) * min(a, b);
        blocks = blocks << 1 | (b < a);
      }
      if (error < bestError) {
        bestError = error;
        best = {light, dark, blocks};
      }
    }
  }
  return best;
}

// ---------------------------------------------------------------- order

static const char MARKER[] = "[DRAW";

void OrderFilter::reset() {
  found = inside = false;
  held = note = "";
}

String OrderFilter::feed(const char *text) {
  String plain;
  for (; *text != 0; text++) {
    char c = *text;
    if (inside) {
      if (c == ']') inside = false;
      else if (note.length() < 600 && (note.length() > 0 || !strchr(": \n", c))) note += c;
    } else if (!found && toupper((uint8_t) c) == MARKER[held.length()]) {
      held += c;
      if (held.length() < sizeof(MARKER) - 1) continue;
      held = "";
      found = inside = true;
    } else {
      plain += held;
      held = "";
      if (!found && c == MARKER[0]) held += c;
      else plain += c;
    }
  }
  return plain;
}

String OrderFilter::finish() {
  String rest = held;
  held = "";
  inside = false;
  return rest;
}

}  // namespace drawing
