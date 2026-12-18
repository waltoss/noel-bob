// Scene: Marseille by night, with the CMA CGM tower in the middle.
//
// The whole picture is kept in memory as a "background": one small number per
// pixel (an Ink) that says which colour of the PALETTE goes there. Anything
// that moves on screen (Bob, the rope, the snow) is drawn over it, and the
// background is used to repair the screen behind it afterwards.
#pragma once

#include <Adafruit_GFX.h>
#include <Shapes.h>

using easel::rgb;

namespace tower {

constexpr int16_t SCENE_WIDTH = 240;
constexpr int16_t SCENE_HEIGHT = 320;

// --- Tunables: the tower's shape (all in screen pixels)
constexpr int16_t TOWER_TOP = 26;         // roof of the right sail, the tallest
constexpr int16_t TOWER_BASE = 284;
constexpr int16_t LEFT_SAIL_TOP = 32;
constexpr int16_t CORE_TOP = 36;          // the dark part between the two sails
constexpr float TOWER_LEFT = 50;          // outer edges at the top
constexpr float TOWER_RIGHT = 190;
constexpr float FLARE_LEFT = 14;          // how far the base spreads outwards
constexpr float FLARE_RIGHT = 12;
constexpr float PINCH_HEIGHT = 0.78;      // where the sails nearly touch (0 = top, 1 = base)
constexpr int16_t FLOOR_HEIGHT = 8;
constexpr int16_t LEFT_SAIL_COLUMNS = 5;  // windows per floor
constexpr int16_t RIGHT_SAIL_COLUMNS = 6;

// --- Tunables: the rest of the picture
constexpr int16_t HORIZON = 262;
constexpr int16_t QUAY_TOP = 282;
constexpr int16_t SEA_TOP = 286;
constexpr int16_t STAR_COUNT = 45;

// --- Palette. The order of Ink and PALETTE must match.
enum Ink : uint8_t {
  SKY_0, SKY_1, SKY_2, SKY_3, SKY_4, SKY_5,
  STAR, MOON, HILL_FAR, HILL_NEAR, BASILICA, STATUE,
  CITY, CITY_WINDOW, QUAY, SEA, SEA_GLINT,
  CORE, GLASS_LEFT, GLASS_RIGHT, GLASS_SHINE, FRAME,
  LIT_WARM, LIT_GOLD, LIT_RED, LIT_GREEN,
  SNOW, CRANE, MESSAGE, HUD,
  INK_COUNT,
  NO_INK = 255,
};

constexpr uint16_t PALETTE[INK_COUNT] = {
  rgb(6, 10, 36), rgb(8, 16, 48), rgb(12, 24, 62), rgb(18, 34, 78), rgb(28, 46, 94), rgb(44, 60, 108),
  rgb(220, 225, 255), rgb(250, 245, 210), rgb(22, 30, 52), rgb(14, 20, 36), rgb(60, 56, 60), rgb(255, 200, 60),
  rgb(20, 22, 34), rgb(240, 200, 110), rgb(70, 70, 80), rgb(8, 24, 52), rgb(40, 70, 110),
  rgb(10, 12, 20), rgb(40, 84, 104), rgb(28, 66, 92), rgb(70, 120, 140), rgb(16, 34, 48),
  rgb(255, 214, 120), rgb(255, 176, 60), rgb(235, 50, 50), rgb(60, 210, 90),
  rgb(255, 255, 255), rgb(150, 150, 160), rgb(255, 215, 80), rgb(200, 215, 235),
};

// Where the tower's edges are on one row of pixels.
struct TowerRow {
  int16_t leftOuter;
  int16_t leftInner;
  int16_t rightInner;
  int16_t rightOuter;
};

// One window: `id` is unique per window, `frame` is true on its border.
struct WindowCell {
  int16_t id;
  bool frame;
};

constexpr int16_t TOWER_ROWS = TOWER_BASE - TOWER_TOP + 1;
constexpr int16_t FLOOR_COUNT = TOWER_ROWS / FLOOR_HEIGHT + 1;
constexpr int16_t WINDOW_ID_COUNT = (LEFT_SAIL_COLUMNS + RIGHT_SAIL_COLUMNS) * FLOOR_COUNT;

inline GFXcanvas8 *background = nullptr;
inline TowerRow towerRows[TOWER_ROWS];
inline uint8_t windowExists[(WINDOW_ID_COUNT + 7) / 8];
inline uint8_t windowLit[(WINDOW_ID_COUNT + 7) / 8];
inline int16_t windowTotal = 0;
inline int16_t windowLitCount = 0;

inline bool getBit(const uint8_t *bits, int16_t index) { return bits[index >> 3] & (1 << (index & 7)); }
inline void setBit(uint8_t *bits, int16_t index) { bits[index >> 3] |= (1 << (index & 7)); }

inline uint8_t &backgroundAt(int16_t x, int16_t y) {
  return background->getBuffer()[y * SCENE_WIDTH + x];
}

// ---------- Tower ----------

inline float mix(float from, float to, float amount) { return from + (to - from) * amount; }

// The two glass "sails" lean towards each other, nearly touch at PINCH_HEIGHT,
// then spread out again at the base, like the real tower.
inline TowerRow computeTowerRow(int16_t y) {
  float t = static_cast<float>(y - TOWER_TOP) / (TOWER_BASE - TOWER_TOP);
  float flare = t * t * t * t * t;
  float leftInner, rightInner;
  if (t < PINCH_HEIGHT) {
    float s = t / PINCH_HEIGHT;
    leftInner = mix(96, 113, s);
    rightInner = mix(138, 117, s);
  } else {
    float s = (t - PINCH_HEIGHT) / (1 - PINCH_HEIGHT);
    s *= s;
    leftInner = mix(113, 84, s);
    rightInner = mix(117, 140, s);
  }
  return {static_cast<int16_t>(lroundf(TOWER_LEFT - FLARE_LEFT * flare)),
          static_cast<int16_t>(lroundf(leftInner)),
          static_cast<int16_t>(lroundf(rightInner)),
          static_cast<int16_t>(lroundf(TOWER_RIGHT + FLARE_RIGHT * flare))};
}

// Which window is at this pixel? Returns false outside the glass.
inline bool windowAt(int16_t x, int16_t y, WindowCell &cell) {
  if (y < TOWER_TOP || y > TOWER_BASE) return false;
  const TowerRow &row = towerRows[y - TOWER_TOP];
  int16_t from, to, top, columns, firstColumn;
  if (x >= row.leftOuter && x < row.leftInner) {
    from = row.leftOuter, to = row.leftInner, top = LEFT_SAIL_TOP;
    columns = LEFT_SAIL_COLUMNS, firstColumn = 0;
  } else if (x > row.rightInner && x <= row.rightOuter) {
    from = row.rightInner + 1, to = row.rightOuter + 1, top = TOWER_TOP;
    columns = RIGHT_SAIL_COLUMNS, firstColumn = LEFT_SAIL_COLUMNS;
  } else {
    return false;
  }
  if (y < top) return false;
  int16_t column = (x - from) * columns / (to - from);
  bool leftBorder = x == from || (x - 1 - from) * columns / (to - from) != column;
  cell.frame = leftBorder || (y - top) % FLOOR_HEIGHT == 0;
  cell.id = (firstColumn + column) * FLOOR_COUNT + (y - top) / FLOOR_HEIGHT;
  return true;
}

inline uint8_t scramble(int16_t id) { return (static_cast<uint32_t>(id) * 2654435761u) >> 24; }

// Colour of the tower at this pixel, or NO_INK outside the tower.
inline Ink towerInkAt(int16_t x, int16_t y) {
  WindowCell cell;
  if (windowAt(x, y, cell)) {
    if (cell.frame) return FRAME;
    uint8_t dice = scramble(cell.id);
    if (getBit(windowLit, cell.id)) {
      if (dice % 9 == 0) return LIT_RED;
      if (dice % 9 == 1) return LIT_GREEN;
      return dice % 2 ? LIT_WARM : LIT_GOLD;
    }
    if (dice % 7 == 0) return GLASS_SHINE;  // a few panes catch the moonlight
    return cell.id < LEFT_SAIL_COLUMNS * FLOOR_COUNT ? GLASS_LEFT : GLASS_RIGHT;
  }
  if (y >= CORE_TOP && y <= TOWER_BASE) {
    const TowerRow &row = towerRows[y - TOWER_TOP];
    if (x >= row.leftInner && x <= row.rightInner) return CORE;
  }
  return NO_INK;
}

// Redraws the tower pixels of a rectangle (after a window changed).
inline void drawTower(int16_t x, int16_t y, int16_t w, int16_t h) {
  int16_t right = min<int16_t>(x + w, SCENE_WIDTH), bottom = min<int16_t>(y + h, SCENE_HEIGHT);
  for (int16_t py = max<int16_t>(y, 0); py < bottom; py++) {
    for (int16_t px = max<int16_t>(x, 0); px < right; px++) {
      Ink ink = towerInkAt(px, py);
      if (ink != NO_INK) backgroundAt(px, py) = ink;
    }
  }
}

// The roof's height at column x, or -1 if the tower has no roof there.
inline int16_t roofAt(int16_t x) {
  const TowerRow &top = towerRows[CORE_TOP - TOWER_TOP];
  if (x >= top.leftOuter && x < top.leftInner) return LEFT_SAIL_TOP;
  if (x >= top.leftInner && x <= top.rightInner) return CORE_TOP;
  if (x > top.rightInner && x <= top.rightOuter) return TOWER_TOP;
  return -1;
}

// ---------- Backdrop ----------

inline void drawBackdrop(GFXcanvas8 &g) {
  // Night sky, lighter towards the horizon. The checkerboard offset blends
  // each band into the next.
  for (int16_t y = 0; y < HORIZON; y++) {
    for (int16_t x = 0; x < SCENE_WIDTH; x++) {
      int16_t shifted = y + (((x ^ y) & 1) ? 14 : 0);
      g.drawPixel(x, y, SKY_0 + min(5, shifted * 6 / HORIZON));
    }
  }
  randomSeed(13);  // same "random" picture at every start
  for (int16_t i = 0; i < STAR_COUNT; i++) g.drawPixel(random(SCENE_WIDTH), random(200), STAR);
  g.fillCircle(210, 52, 11, MOON);
  g.fillCircle(205, 48, 10, SKY_1);  // bite out of the moon: a crescent

  // Hills behind the city.
  for (int16_t x = 0; x < SCENE_WIDTH; x++) {
    int16_t top = 232 + 9 * sinf(x * 0.035f) + 5 * sinf(x * 0.09f + 2);
    g.drawFastVLine(x, top, HORIZON - top, HILL_FAR);
  }
  // Notre-Dame de la Garde on its hill, with the golden statue on top.
  easel::fillEllipse(g, {20, HORIZON}, 46, 30, HILL_NEAR);
  easel::fillEllipse(g, {232, HORIZON + 4}, 40, 18, HILL_NEAR);
  g.fillRect(9, 226, 18, 7, BASILICA);
  g.fillRect(22, 214, 5, 13, BASILICA);
  g.fillRect(23, 209, 3, 5, STATUE);

  // City: low buildings with a few lit windows.
  g.fillRect(0, HORIZON, SCENE_WIDTH, QUAY_TOP - HORIZON, CITY);
  for (int16_t x = 0; x < SCENE_WIDTH;) {
    int16_t w = random(8, 18), h = random(6, 22);
    g.fillRect(x, QUAY_TOP - h, w - 1, h, CITY);
    for (int16_t wy = QUAY_TOP - h + 2; wy < QUAY_TOP - 2; wy += 3) {
      for (int16_t wx = x + 1; wx < x + w - 2; wx += 3) {
        if (random(100) < 30) g.drawPixel(wx, wy, CITY_WINDOW);
      }
    }
    x += w;
  }

  // Quay and sea.
  g.fillRect(0, QUAY_TOP, SCENE_WIDTH, SEA_TOP - QUAY_TOP, QUAY);
  g.fillRect(0, SEA_TOP, SCENE_WIDTH, SCENE_HEIGHT - SEA_TOP, SEA);
  for (int16_t i = 0; i < 70; i++) {
    g.drawFastHLine(random(SCENE_WIDTH), random(SEA_TOP + 2, SCENE_HEIGHT), random(3, 9), SEA_GLINT);
  }
  randomSeed(micros());
}

// Builds the whole background. Returns false if there is not enough memory.
inline bool buildScene() {
  background = new GFXcanvas8(SCENE_WIDTH, SCENE_HEIGHT);
  if (!background || !background->getBuffer()) return false;

  for (int16_t y = TOWER_TOP; y <= TOWER_BASE; y++) towerRows[y - TOWER_TOP] = computeTowerRow(y);
  drawBackdrop(*background);
  drawTower(0, 0, SCENE_WIDTH, SCENE_HEIGHT);

  // Count the windows, so we know when they are all lit.
  for (int16_t y = TOWER_TOP; y <= TOWER_BASE; y++) {
    for (int16_t x = 0; x < SCENE_WIDTH; x++) {
      WindowCell cell;
      if (windowAt(x, y, cell) && !cell.frame && !getBit(windowExists, cell.id)) {
        setBit(windowExists, cell.id);
        windowTotal++;
      }
    }
  }
  return true;
}

}  // namespace tower
