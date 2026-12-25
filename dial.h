// Pretends to call the service by telephone, as in 1984. Used by screen only.
#pragma once
#include <Minitel1B_Hard.h>

namespace dial {

void begin(Minitel &minitel, const char *service, bool sound);   // on an empty screen
bool animate(Minitel &minitel);                    // call often. False when connected
void showEnd(Minitel &minitel, const char *service, unsigned long seconds);

}  // namespace dial
