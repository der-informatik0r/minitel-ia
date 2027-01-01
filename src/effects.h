// The animations of the themes. Used by screen only, which also decides when they run.
#pragma once
#include <Minitel1B_Hard.h>
#include "themes.h"

namespace effects {

const int WAIT_WIDTH = 16;       // characters used on the waiting row

void beginWait();
void wait(Minitel &minitel, Motion motion, int row);    // call often, keeps its own pace

void beginSleep();
void sleep(Minitel &minitel, Motion motion);            // same, on an otherwise empty screen

}  // namespace effects
