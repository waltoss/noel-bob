// Interactive touch calibration.
// Each target sits at a known pixel. Averaging many raw readings per target
// removes jitter; the raw value at each screen edge is then extrapolated.
#include <Arduino.h>

#include "Easel.h"

namespace easel {

namespace {

constexpr int16_t TARGET_MARGIN = 20;      // target distance from the edges, px
constexpr int16_t TARGET_ARM = 12;         // half-length of the cross, px
constexpr uint8_t SAMPLES_AVERAGED = 40;   // readings averaged per target
constexpr uint8_t SAMPLES_SKIPPED = 8;     // first readings dropped (stylus settling)
constexpr uint8_t SAMPLE_INTERVAL_MS = 8;

struct RawAverage {
  float x;
  float y;
};

void drawTarget(int16_t x, int16_t y, uint16_t color) {
  display.drawFastHLine(x - TARGET_ARM, y, 2 * TARGET_ARM + 1, color);
  display.drawFastVLine(x, y - TARGET_ARM, 2 * TARGET_ARM + 1, color);
  display.drawCircle(x, y, TARGET_ARM / 2, color);
}

// Averages raw readings while the stylus is held. Returns false if it was
// lifted before enough readings were collected.
bool sampleWhileHeld(RawAverage &average) {
  long sumX = 0, sumY = 0;
  uint8_t count = 0;
  TouchPoint raw;
  while (count < SAMPLES_SKIPPED + SAMPLES_AVERAGED) {
    if (!readRawTouch(raw)) return false;
    if (count >= SAMPLES_SKIPPED) {
      sumX += raw.x;
      sumY += raw.y;
    }
    count++;
    delay(SAMPLE_INTERVAL_MS);
  }
  average = {static_cast<float>(sumX) / SAMPLES_AVERAGED,
             static_cast<float>(sumY) / SAMPLES_AVERAGED};
  return true;
}

// Shows a target and waits for one long, steady press on it.
RawAverage measureTarget(int16_t x, int16_t y) {
  RawAverage average;
  while (true) {
    drawTarget(x, y, ILI9341_WHITE);
    while (!isTouched()) delay(5);
    bool steady = sampleWhileHeld(average);
    if (steady) drawTarget(x, y, ILI9341_GREEN);
    waitForRelease();
    if (steady) break;
  }
  drawTarget(x, y, ILI9341_BLACK);
  return average;
}

}  // namespace

void runCalibration() {
  const int16_t left = TARGET_MARGIN, right = SCREEN_WIDTH - 1 - TARGET_MARGIN;
  const int16_t top = TARGET_MARGIN, bottom = SCREEN_HEIGHT - 1 - TARGET_MARGIN;

  display.fillScreen(ILI9341_BLACK);
  display.setTextSize(2);
  display.setTextColor(ILI9341_WHITE);
  display.setCursor(40, 95);
  display.print("Appuie sur chaque");
  display.setCursor(40, 120);
  display.print("croix et maintiens");

  RawAverage topLeft = measureTarget(left, top);
  RawAverage topRight = measureTarget(right, top);
  RawAverage bottomRight = measureTarget(right, bottom);
  RawAverage bottomLeft = measureTarget(left, bottom);

  // Raw value along each line of targets, then extended out to the screen edge.
  float rawLeft = (topLeft.x + bottomLeft.x) / 2;
  float rawRight = (topRight.x + bottomRight.x) / 2;
  float rawTop = (topLeft.y + topRight.y) / 2;
  float rawBottom = (bottomLeft.y + bottomRight.y) / 2;
  float rawPerPixelX = (rawRight - rawLeft) / (right - left);
  float rawPerPixelY = (rawBottom - rawTop) / (bottom - top);

  Calibration result = {
      static_cast<int16_t>(lroundf(rawLeft - TARGET_MARGIN * rawPerPixelX)),
      static_cast<int16_t>(lroundf(rawRight + TARGET_MARGIN * rawPerPixelX)),
      static_cast<int16_t>(lroundf(rawTop - TARGET_MARGIN * rawPerPixelY)),
      static_cast<int16_t>(lroundf(rawBottom + TARGET_MARGIN * rawPerPixelY)),
  };
  setCalibration(result);
  Serial.printf("[easel] calibration saved: left=%d right=%d top=%d bottom=%d\n",
                result.left, result.right, result.top, result.bottom);
  display.fillScreen(ILI9341_BLACK);
}

}  // namespace easel
