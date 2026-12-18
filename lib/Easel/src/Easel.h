// Easel: the hardware layer of the drawing gadget.
// Call easel::begin() once, then draw on easel::display and read the stylus
// with easel::readTouch().
#pragma once

#include <Adafruit_GFX.h>
#include <Adafruit_ILI9341.h>

namespace easel {

// Screen size in landscape orientation, in pixels.
constexpr int16_t SCREEN_WIDTH = 320;
constexpr int16_t SCREEN_HEIGHT = 240;

// Speed of the USB serial link (used by `python gadget.py monitor` and `log`).
constexpr uint32_t SERIAL_BAUD = 115200;

struct TouchPoint {
  int16_t x;
  int16_t y;
  uint16_t pressure;  // rough estimate: higher = pressed harder
};

// Raw touch readings (about 0..4095) at each edge of the screen.
struct Calibration {
  int16_t left;
  int16_t right;
  int16_t top;
  int16_t bottom;
};

// The display. Full drawing API: Adafruit GFX (fillCircle, drawLine, print...).
extern Adafruit_ILI9341 display;

// Starts serial, display and touch, and loads the saved calibration.
void begin();

// Landscape is 320 wide x 240 tall (the default). Portrait is 240 wide x 320
// tall. Drawing and readTouch() both follow the chosen orientation.
enum class Orientation { Landscape, Portrait };
void setOrientation(Orientation orientation);

// Stylus position in screen pixels. Returns false when nothing touches.
bool readTouch(TouchPoint &point);

// Same, in raw panel units, before calibration is applied.
bool readRawTouch(TouchPoint &point);

bool isTouched();

// Blocks until the stylus is lifted.
void waitForRelease();

Calibration calibration();

// Applies a calibration and saves it to flash, so it survives restarts.
void setCalibration(const Calibration &calibration);

// Interactive routine: shows four targets to press, then saves the result.
void runCalibration();

}  // namespace easel
