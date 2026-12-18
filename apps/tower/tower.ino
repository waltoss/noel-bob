// Tower: Bob, in a Santa hat, hangs on his rope in front of the CMA CGM tower
// while it snows over Marseille. Touch the screen and he follows the stylus;
// let go and he swings like a pendulum. Every window he passes lights up.
// The game itself is in TowerGame.h (the menu app uses it too).
//   python gadget.py flash tower
//   python gadget.py screenshot   saves what the board is drawing to build/screenshot.png

#include <Easel.h>

#include "TowerGame.h"

void setup() {
  easel::begin();
  tower::begin();
}

void loop() { tower::update(); }
