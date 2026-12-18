// Ski: Bob skis down an endless slope. Touch the screen and he steers towards
// the stylus. Dodge the pines and rocks, take the blue jumps, grab the gifts.
// The game itself is in SkiGame.h (the menu app uses it too).
//   python gadget.py flash ski
//   python gadget.py screenshot   saves what the board is drawing to build/screenshot.png

#include <Easel.h>

#include "SkiGame.h"

void setup() {
  easel::begin();
  ski::begin();
}

void loop() { ski::update(); }
