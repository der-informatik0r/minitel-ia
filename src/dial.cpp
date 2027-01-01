#include "dial.h"

namespace dial {

static const char *service;
static bool sound;
static int step;
static unsigned long next;

static void text(Minitel &minitel, int x, int y, const String &text, byte shade = CARACTERE_CYAN) {
  minitel.newXY(x, y);
  minitel.attributs(shade);
  minitel.print(text);
}

static void heading(Minitel &minitel, int y) {
  minitel.newXY(17, y);
  minitel.attributs(DOUBLE_GRANDEUR);
  minitel.print("3615");
}

void begin(Minitel &minitel, const char *name, bool withSound) {
  service = name;
  sound = withSound;
  step = 0;
  next = millis() + 900;
  heading(minitel, 5);
  text(minitel, 9, 10, "Tonalité...");
}

bool animate(Minitel &minitel) {
  if ((long) (millis() - next) < 0) return true;
  static const char number[] = "3615";
  static const int SIGNAL = 14;                    // characters
  const int letters = strlen(service);
  int s = step++;
  unsigned long pause = 0;

  if (s == 0) {
    text(minitel, 9, 11, "Numérotation");
  } else if (s <= 4) {
    text(minitel, 21 + s * 2, 11, String(number[s - 1]), CARACTERE_BLANC);
    if (sound) minitel.bip();
    pause = 420;
  } else if (s == 5) {
    text(minitel, 9, 13, "Porteuse");
    pause = 500;
  } else if (s <= 5 + SIGNAL) {                    // the tone of the modem
    static const byte wave[] = {0b001100, 0b110000, 0b001100, 0b000011};
    int i = s - 6;
    minitel.newXY(23 + i, 13);
    minitel.graphicMode();
    minitel.attributs(i % 3 == 0 ? CARACTERE_CYAN : CARACTERE_BLANC);
    minitel.graphic(wave[i % 4]);
    pause = 80;
  } else if (s == 6 + SIGNAL) {
    text(minitel, 9, 15, "Code");
    pause = 300;
  } else if (s <= 6 + SIGNAL + letters) {
    int i = s - 7 - SIGNAL;
    text(minitel, 23 + i, 15, String(service[i]), CARACTERE_BLANC);
    pause = 120;
  } else if (s == 7 + SIGNAL + letters) {
    text(minitel, 9, 18, "Connexion établie", CARACTERE_BLANC);
    if (sound) minitel.bip();
    pause = 900;
  } else {
    return false;
  }
  next = millis() + pause;
  return true;
}

void showEnd(Minitel &minitel, const char *name, unsigned long seconds) {
  heading(minitel, 5);
  text(minitel, 9, 9, String("Connexion ") + name + " terminée", CARACTERE_BLANC);
  text(minitel, 9, 12, "Durée");
  text(minitel, 17, 12, String((int) (seconds / 60)) + " min " + String((int) (seconds % 60)) + " s", CARACTERE_BLANC);
  text(minitel, 9, 13, "Coût");
  text(minitel, 17, 13, String((int) (seconds / 60 + 1)) + " F (imaginaires)", CARACTERE_BLANC);
  text(minitel, 1, 24, "CONNEXION/FIN = call again");
}

}  // namespace dial
