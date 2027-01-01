#include "textclean.h"

void TextCleaner::reset() { *this = TextCleaner(); }

String TextCleaner::feed(const char *utf8) {
  String out;
  for (; *utf8; utf8++) {
    uint8_t b = *utf8;
    if (b < 0x80)                { missing = 0; character(b, out); }
    else if ((b & 0xC0) == 0x80) {
      if (missing == 0) continue;                       // stray byte
      code = (code << 6) | (b & 0x3F);
      if (--missing == 0) character(code, out);
    }
    else if ((b & 0xE0) == 0xC0) { code = b & 0x1F; missing = 1; }
    else if ((b & 0xF0) == 0xE0) { code = b & 0x0F; missing = 2; }
    else                         { code = b & 0x07; missing = 3; }
  }
  return out;
}

String TextCleaner::finish() {
  String out;
  settleMarks('\n', out);
  return out;
}

// Decides what a run of * _ ~ # was, now that the character after it is known.
void TextCleaner::settleMarks(char next, String &out) {
  if (marks == 0) return;
  int n = marks;
  char m = mark;
  marks = 0;
  bool lineStart = before == '\n';
  bool keep;
  if (m == '#')      keep = !(lineStart && next == ' ');                    // heading
  else if (m == '*') {
    if (n == 1 && lineStart && next == ' ') { plain("-", out); return; }    // bullet
    keep = n == 1 && ((before == ' ' && next == ' ') || (isdigit(before) && isdigit(next)));
  }
  else               keep = n == 1;                                         // single _ or ~
  if (!keep) return;
  char text[2] = {m, 0};
  for (int i = 0; i < n; i++) plain(text, out);
}

void TextCleaner::plain(const char *text, String &out) {
  if (*text == ' ' && before == '\n') return;           // no indentation, saves columns
  if (started) for (int i = 0; i < newlines && i < 2; i++) out += '\n';
  newlines = 0;
  started = true;
  out += text;
  while (text[1]) text++;
  before = *text;
}

void TextCleaner::character(uint32_t c, String &out) {
  if (c == '*' || c == '_' || c == '~' || c == '#') {
    if (marks > 0 && mark != (char) c) settleMarks((char) c, out);
    mark = (char) c;
    marks++;
    return;
  }
  settleMarks(c < 0x80 ? (char) c : 'x', out);

  if (c == '\n') { newlines++; before = '\n'; return; }
  if (c == '\t') c = ' ';
  if (c < 0x20 || c == 0x7F || c == '`') return;
  if (c < 0x80 && c != '^') {
    char text[2] = {(char) c, 0};
    plain(text, out);
    return;
  }

  const char *text = "";
  switch (c) {
    case '^': text = "\u2191"; break;
    // shown by the Minitel as they are
    case 0xA3: text = "\u00a3"; break;   case 0xA7: text = "\u00a7"; break;
    case 0xB0: text = "\u00b0"; break;   case 0xB1: text = "\u00b1"; break;
    case 0xBC: text = "\u00bc"; break;   case 0xBD: text = "\u00bd"; break;
    case 0xBE: text = "\u00be"; break;   case 0xF7: text = "\u00f7"; break;
    case 0xE0: text = "\u00e0"; break;   case 0xE2: text = "\u00e2"; break;
    case 0xE4: text = "\u00e4"; break;   case 0xE7: text = "\u00e7"; break;
    case 0xE8: text = "\u00e8"; break;   case 0xE9: text = "\u00e9"; break;
    case 0xEA: text = "\u00ea"; break;   case 0xEB: text = "\u00eb"; break;
    case 0xEE: text = "\u00ee"; break;   case 0xEF: text = "\u00ef"; break;
    case 0xF4: text = "\u00f4"; break;   case 0xF6: text = "\u00f6"; break;
    case 0xF9: text = "\u00f9"; break;   case 0xFB: text = "\u00fb"; break;
    case 0xFC: text = "\u00fc"; break;
    case 0x152: text = "\u0152"; break;  case 0x153: text = "\u0153"; break;
    case 0x2190: text = "\u2190"; break; case 0x2191: text = "\u2191"; break;
    case 0x2192: text = "\u2192"; break; case 0x2193: text = "\u2193"; break;
    // replaced
    case 0xA0: case 0x2007: case 0x2009: case 0x200A: case 0x202F: text = " "; break;
    case 0x2018: case 0x2019: case 0x201A: case 0x2032: case 0xB4: text = "'"; break;
    case 0x201C: case 0x201D: case 0x201E: case 0x2033: case 0xAB: case 0xBB: text = "\""; break;
    case 0x2010: case 0x2011: case 0x2012: case 0x2013: case 0x2014: case 0x2015:
    case 0x2212: case 0x2022: case 0xB7: text = "-"; break;
    case 0x2026: text = "..."; break;
    case 0x20AC: text = "EUR"; break;
    case 0xD7:   text = "x"; break;
    case 0x2248: text = "~"; break;
    case 0x2264: text = "<="; break;     case 0x2265: text = ">="; break;
    case 0xB2:   text = "2"; break;      case 0xB3:   text = "3"; break;
    case 0xDF:   text = "ss"; break;
    case 0xC6:   text = "AE"; break;     case 0xE6:   text = "ae"; break;
    default:
      // Other accented Latin letters lose their accent. Emoji and the rest are dropped.
      if (c >= 0xC0 && c <= 0xFF) {
        static const char base[] = "AAAAAAACEEEEIIIIDNOOOOOxOUUUUYTsaaaaaaaceeeeiiiidnooooo/ouuuuyty";
        char letter[2] = {base[c - 0xC0], 0};
        plain(letter, out);
      }
      return;
  }
  plain(text, out);
}
