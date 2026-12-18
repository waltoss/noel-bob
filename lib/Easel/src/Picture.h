// Picture: the whole screen, kept in memory.
//
// Draw on it like on the display (it speaks Adafruit GFX), then call show()
// to copy it to the screen. Because the picture stays in memory, anything
// drawn on the screen over it (the snow) can be wiped off again by copying
// the picture's pixels back.
//
// It takes about half of the board's free memory, so keep only one, and
// delete it before starting something else that needs room.
#pragma once

#include <Easel.h>

class Picture : public Adafruit_GFX {
 public:
  static constexpr int16_t WIDTH = 240;
  static constexpr int16_t HEIGHT = 320;

  Picture() : Adafruit_GFX(WIDTH, HEIGHT) {
    for (uint16_t *&strip : strips) strip = new (std::nothrow) uint16_t[WIDTH * STRIP_ROWS]();
  }
  ~Picture() {
    for (uint16_t *strip : strips) delete[] strip;
  }
  Picture(const Picture &) = delete;
  Picture &operator=(const Picture &) = delete;

  // False if the board did not have enough memory. The picture can still be
  // used: the missing parts simply stay black.
  bool complete() const {
    for (const uint16_t *strip : strips) {
      if (!strip) return false;
    }
    return true;
  }

  void drawPixel(int16_t x, int16_t y, uint16_t color) override {
    if (uint16_t *pixel = find(x, y)) *pixel = color;
  }

  // Colour at (x, y). Black outside the picture.
  uint16_t pixelAt(int16_t x, int16_t y) const {
    const uint16_t *pixel = find(x, y);
    return pixel ? *pixel : 0;
  }

  // Copies rows fromY (included) to toY (excluded) to the screen.
  void show(int16_t fromY = 0, int16_t toY = HEIGHT) const {
    fromY = max<int16_t>(fromY, 0);
    toY = min<int16_t>(toY, HEIGHT);
    while (fromY < toY) {
      int16_t rows = min<int16_t>(toY - fromY, STRIP_ROWS - fromY % STRIP_ROWS);
      if (uint16_t *pixels = find(0, fromY)) easel::display.drawRGBBitmap(0, fromY, pixels, WIDTH, rows);
      fromY += rows;
    }
  }

 private:
  // One block this big is more than the board can give, so the picture is
  // kept as a stack of strips.
  static constexpr int16_t STRIP_ROWS = 32;

  uint16_t *find(int16_t x, int16_t y) const {
    if (x < 0 || x >= WIDTH || y < 0 || y >= HEIGHT) return nullptr;
    uint16_t *strip = strips[y / STRIP_ROWS];
    return strip ? strip + (y % STRIP_ROWS) * WIDTH + x : nullptr;
  }

  uint16_t *strips[HEIGHT / STRIP_ROWS];
};
