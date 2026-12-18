// Snowfall: snow falling on the screen, in front of a Picture.
//
// Call update() as often as possible: it moves the flakes at their own pace
// and repairs the screen behind them from the picture. Nothing else is
// needed; if the picture is shown again and covers some flakes, they are
// back within a blink.
#pragma once

#include <Easel.h>
#include <Shapes.h>

#include "Picture.h"

// --- Tunables
constexpr int16_t SNOW_FLAKE_COUNT = 80;
constexpr int16_t SNOW_GRAIN = 2;             // px: size of a flake
constexpr float SNOW_SPEED_MIN = 12;          // grains per second
constexpr float SNOW_SPEED_MAX = 36;
constexpr uint8_t SNOW_DRIFT_PERCENT = 25;    // chance to step sideways on the way down
constexpr uint16_t SNOW_ON_DARK = easel::rgb(215, 225, 245);
constexpr uint16_t SNOW_ON_LIGHT = easel::rgb(160, 180, 215);  // white on white would not show

class Snowfall {
 public:
  // The picture must stay alive as long as the snow falls.
  explicit Snowfall(const Picture &behind) : behind(behind) {
    for (Flake &flake : flakes) {
      restart(flake);
      flake.row = random(ROWS);  // start spread over the whole sky
      flake.exactRow = flake.row;
    }
    lastMicros = micros();
  }

  // Moves the flakes by the time that passed since the last call.
  void update() {
    uint32_t now = micros();
    float seconds = min((now - lastMicros) / 1e6f, 0.05f);
    lastMicros = now;

    easel::display.startWrite();
    for (Flake &flake : flakes) {
      flake.exactRow += flake.speed * seconds;
      while (flake.row < static_cast<int16_t>(flake.exactRow)) stepDown(flake);
    }
    easel::display.endWrite();
  }

  // Adds the flakes of screen row y to a row of pixels (for screenshots).
  void layOver(uint16_t *rowPixels, int16_t y) const {
    for (const Flake &flake : flakes) {
      if (flake.row != y / SNOW_GRAIN) continue;
      for (int16_t i = 0; i < SNOW_GRAIN; i++) rowPixels[flake.column * SNOW_GRAIN + i] = colorOf(flake);
    }
  }

 private:
  static constexpr int16_t COLUMNS = Picture::WIDTH / SNOW_GRAIN;
  static constexpr int16_t ROWS = Picture::HEIGHT / SNOW_GRAIN;

  // Flakes live on a grid of grains, so they never leave half-wiped pixels.
  struct Flake {
    int16_t column;
    int16_t row;
    float exactRow;
    float speed;
  };

  static void restart(Flake &flake) {
    flake.column = random(COLUMNS);
    flake.row = 0;
    flake.exactRow = 0;
    flake.speed = SNOW_SPEED_MIN + random(1000) / 1000.0f * (SNOW_SPEED_MAX - SNOW_SPEED_MIN);
  }

  // A flake takes a tint that stands out from what is behind it.
  uint16_t colorOf(const Flake &flake) const {
    uint16_t under = behind.pixelAt(flake.column * SNOW_GRAIN, flake.row * SNOW_GRAIN);
    uint8_t green = (under >> 5) & 0x3F;  // of 63: a good hint of how bright the pixel is
    return green > 40 ? SNOW_ON_LIGHT : SNOW_ON_DARK;
  }

  // One grain down: wipe the flake where it was, draw it where it is now.
  // Must be called between display.startWrite() and endWrite().
  void stepDown(Flake &flake) {
    int16_t x = flake.column * SNOW_GRAIN, y = flake.row * SNOW_GRAIN;
    uint16_t under[SNOW_GRAIN * SNOW_GRAIN];
    for (int16_t i = 0; i < SNOW_GRAIN * SNOW_GRAIN; i++) {
      under[i] = behind.pixelAt(x + i % SNOW_GRAIN, y + i / SNOW_GRAIN);
    }
    easel::display.setAddrWindow(x, y, SNOW_GRAIN, SNOW_GRAIN);
    easel::display.writePixels(under, SNOW_GRAIN * SNOW_GRAIN);

    if (flake.row + 1 >= ROWS) {
      restart(flake);
    } else {
      flake.row++;
      if (random(100) < SNOW_DRIFT_PERCENT) {
        flake.column = constrain(flake.column + (random(2) ? 1 : -1), 0, COLUMNS - 1);
      }
    }
    easel::display.writeFillRect(flake.column * SNOW_GRAIN, flake.row * SNOW_GRAIN, SNOW_GRAIN, SNOW_GRAIN,
                                 colorOf(flake));
  }

  const Picture &behind;
  Flake flakes[SNOW_FLAKE_COUNT];
  uint32_t lastMicros;
};
