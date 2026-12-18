// Touch calibration: press the four targets, then scribble to check the result.
// The calibration is saved on the ESP32 and reused by every other app.
//   python gadget.py flash calibration

#include <Easel.h>

using easel::display;

// --- Tunables
constexpr int16_t TRAIL_RADIUS = 3;
constexpr uint16_t TRAIL_COLOR = ILI9341_YELLOW;
constexpr int16_t HEADER_HEIGHT = 30;

void drawHeader() {
  easel::Calibration c = easel::calibration();
  display.setTextSize(1);
  display.setTextColor(ILI9341_YELLOW);
  display.setCursor(4, 4);
  display.printf("gauche=%d droite=%d haut=%d bas=%d", c.left, c.right, c.top, c.bottom);
  display.setTextColor(ILI9341_WHITE);
  display.setCursor(4, 18);
  display.print("Dessine pour verifier. Bouton EN = recommencer.");
}

void setup() {
  easel::begin();
  easel::runCalibration();
  drawHeader();
}

void loop() {
  easel::TouchPoint point;
  if (!easel::readTouch(point)) return;
  if (point.y > HEADER_HEIGHT + TRAIL_RADIUS) {
    display.fillCircle(point.x, point.y, TRAIL_RADIUS, TRAIL_COLOR);
  }
  delay(5);
}
