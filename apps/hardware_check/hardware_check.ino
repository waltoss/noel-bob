// Hardware check: proves the wiring works.
// Shows a colour test pattern, then a dot follows the stylus while a status
// bar shows the raw and calibrated touch values.
//   python gadget.py flash hardware_check

#include <Easel.h>

using easel::display;

// --- Tunables
constexpr int16_t DOT_RADIUS = 6;
constexpr uint16_t DOT_COLOR = ILI9341_YELLOW;
constexpr int16_t STATUS_BAR_HEIGHT = 16;
constexpr uint16_t BAND_COLORS[] = {ILI9341_RED, ILI9341_GREEN, ILI9341_BLUE,
                                    ILI9341_WHITE};
constexpr int16_t BAND_HEIGHT = 40;

bool dotVisible = false;
int16_t dotX = 0, dotY = 0;

void drawTestPattern() {
  const int16_t bandCount = sizeof(BAND_COLORS) / sizeof(BAND_COLORS[0]);
  const int16_t bandWidth = easel::SCREEN_WIDTH / bandCount;
  for (int16_t i = 0; i < bandCount; i++) {
    display.fillRect(i * bandWidth, STATUS_BAR_HEIGHT, bandWidth, BAND_HEIGHT, BAND_COLORS[i]);
  }
  display.setTextColor(ILI9341_WHITE);
  display.setTextSize(3);
  display.setCursor(30, 100);
  display.print("Ecran OK");
  display.setTextSize(2);
  display.setCursor(30, 150);
  display.print("Touche pour tester");
}

void drawStatusBar(const easel::TouchPoint &raw, const easel::TouchPoint &pixel) {
  display.fillRect(0, 0, easel::SCREEN_WIDTH, STATUS_BAR_HEIGHT, ILI9341_NAVY);
  display.setTextSize(1);
  display.setTextColor(ILI9341_WHITE);
  display.setCursor(4, 4);
  display.printf("brut %4d,%4d  pression %4d  pixel %3d,%3d",
                 raw.x, raw.y, raw.pressure, pixel.x, pixel.y);
}

void moveDot(int16_t x, int16_t y) {
  // Keep the dot fully on screen and out of the status bar.
  x = constrain(x, DOT_RADIUS, easel::SCREEN_WIDTH - 1 - DOT_RADIUS);
  y = constrain(y, STATUS_BAR_HEIGHT + DOT_RADIUS, easel::SCREEN_HEIGHT - 1 - DOT_RADIUS);
  if (dotVisible && x == dotX && y == dotY) return;

  if (dotVisible) display.fillCircle(dotX, dotY, DOT_RADIUS, ILI9341_BLACK);
  display.fillCircle(x, y, DOT_RADIUS, DOT_COLOR);
  dotX = x;
  dotY = y;
  dotVisible = true;
}

void setup() {
  easel::begin();
  drawTestPattern();
}

void loop() {
  easel::TouchPoint raw, pixel;
  if (!easel::readRawTouch(raw) || !easel::readTouch(pixel)) return;

  if (!dotVisible) display.fillScreen(ILI9341_BLACK);  // first touch: clear the pattern
  moveDot(pixel.x, pixel.y);
  drawStatusBar(raw, pixel);
  Serial.printf("touch raw=%d,%d pressure=%d pixel=%d,%d\n",
                raw.x, raw.y, raw.pressure, pixel.x, pixel.y);
  delay(15);
}
