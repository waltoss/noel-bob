// Your turn: a QR code that leads to the code of this gadget, to invite Bob
// to write the next game himself. The screen itself is in YourTurn.h (the
// menu app uses it too).
//   python gadget.py flash your_turn
//   python gadget.py screenshot   saves what the board is drawing to build/screenshot.png

#include <Easel.h>

#include "YourTurn.h"

void setup() {
  easel::begin();
  yourturn::begin();
}

void loop() { yourturn::update(); }
