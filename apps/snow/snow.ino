// Snow: flakes fall and pile up on the ground and on whatever you draw.
// Press harder for a thicker brush. The top bar shows the frame rate and the
// pressure reading; tap "effacer" to start over.
//   python gadget.py flash snow

#include <Easel.h>

using easel::display;

// --- Tunables: snow
constexpr int16_t GRAIN_SIZE = 2;          // size of one snow grain, px
constexpr int16_t FLAKE_COUNT = 150;       // flakes in the air at once
constexpr float FALL_SPEED_MIN = 20;       // grains per second
constexpr float FALL_SPEED_MAX = 60;
constexpr uint8_t DRIFT_PERCENT = 25;      // chance to drift sideways at each step
constexpr uint16_t FLAKE_COLOR = 0xC618;   // light grey while falling
constexpr uint16_t SNOW_COLOR = ILI9341_WHITE;

// --- Tunables: brush
constexpr uint16_t PRESSURE_LIGHT = 500;   // pressure reading for the thinnest line
constexpr uint16_t PRESSURE_HARD = 2400;   // pressure reading for the thickest line
constexpr int16_t BRUSH_RADIUS_MIN = 1;    // px
constexpr int16_t BRUSH_RADIUS_MAX = 9;
constexpr float PRESSURE_SMOOTHING = 0.25; // 0..1, lower = steadier but slower
constexpr uint16_t INK_COLORS[] = {ILI9341_RED, ILI9341_GREEN, 0xFEA0 /* gold */, ILI9341_CYAN};

// --- Tunables: top bar
constexpr int16_t BAR_HEIGHT = 16;
constexpr int16_t CLEAR_BUTTON_WIDTH = 64;
constexpr uint16_t BAR_REFRESH_MS = 500;

// The snow lives on a coarse grid below the top bar: one cell = one grain.
constexpr int16_t GRID_WIDTH = easel::SCREEN_WIDTH / GRAIN_SIZE;
constexpr int16_t GRID_HEIGHT = (easel::SCREEN_HEIGHT - BAR_HEIGHT) / GRAIN_SIZE;

struct Flake {
  int16_t column;
  int16_t row;
  float exactRow;  // fractional position, so slow flakes still move smoothly
  float speed;     // grains per second
};

Flake flakes[FLAKE_COUNT];
uint8_t solidBits[(GRID_WIDTH * GRID_HEIGHT + 7) / 8];  // 1 = ink or settled snow

bool strokeActive = false;
uint8_t touchSamples = 0;  // consecutive readings in the current touch
int16_t lastX = 0, lastY = 0;
float smoothedPressure = 0;
int16_t brushRadius = BRUSH_RADIUS_MIN;
uint8_t inkIndex = 0;

// ---------- Grid ----------

// Walls and ground count as solid; the sky above the grid does not.
bool isSolid(int16_t column, int16_t row) {
  if (column < 0 || column >= GRID_WIDTH || row >= GRID_HEIGHT) return true;
  if (row < 0) return false;
  int32_t index = row * GRID_WIDTH + column;
  return solidBits[index >> 3] & (1 << (index & 7));
}

void markSolid(int16_t column, int16_t row) {
  if (column < 0 || column >= GRID_WIDTH || row < 0 || row >= GRID_HEIGHT) return;
  int32_t index = row * GRID_WIDTH + column;
  solidBits[index >> 3] |= (1 << (index & 7));
}

// Must be called between display.startWrite() and display.endWrite().
void paintCell(int16_t column, int16_t row, uint16_t color) {
  display.writeFillRect(column * GRAIN_SIZE, BAR_HEIGHT + row * GRAIN_SIZE,
                        GRAIN_SIZE, GRAIN_SIZE, color);
}

// ---------- Snow ----------

void respawn(Flake &flake) {
  flake.column = random(GRID_WIDTH);
  flake.row = 0;
  flake.exactRow = 0;
  flake.speed = FALL_SPEED_MIN + random(1000) / 1000.0f * (FALL_SPEED_MAX - FALL_SPEED_MIN);
}

// Moves a flake one row down. Returns false if it settled instead.
bool stepDown(Flake &flake) {
  int16_t below = flake.row + 1;
  int16_t target = flake.column;
  if (random(100) < DRIFT_PERCENT) target += random(2) ? 1 : -1;
  if (isSolid(target, below)) target = flake.column;

  if (isSolid(target, below)) {
    // Blocked: slide off to one side if there is room, otherwise settle here.
    int16_t side = random(2) ? 1 : -1;
    if (!isSolid(flake.column + side, below) && !isSolid(flake.column + side, flake.row)) {
      target = flake.column + side;
    } else if (!isSolid(flake.column - side, below) && !isSolid(flake.column - side, flake.row)) {
      target = flake.column - side;
    } else {
      markSolid(flake.column, flake.row);
      paintCell(flake.column, flake.row, SNOW_COLOR);
      respawn(flake);
      return false;
    }
  }

  paintCell(flake.column, flake.row, ILI9341_BLACK);
  flake.column = target;
  flake.row = below;
  paintCell(flake.column, flake.row, FLAKE_COLOR);
  return true;
}

void updateSnow(float elapsedSeconds) {
  display.startWrite();
  for (Flake &flake : flakes) {
    if (isSolid(flake.column, flake.row)) {  // ink was drawn over it
      respawn(flake);
      continue;
    }
    flake.exactRow += flake.speed * elapsedSeconds;
    while (flake.row < static_cast<int16_t>(flake.exactRow)) {
      if (!stepDown(flake)) break;
    }
  }
  display.endWrite();
}

// ---------- Brush ----------

// Draws a filled circle of ink and makes it solid for the snow.
void stampInk(int16_t centerX, int16_t centerY, int16_t radius, uint16_t color) {
  for (int16_t dy = -radius; dy <= radius; dy++) {
    int16_t y = centerY + dy;
    if (y < BAR_HEIGHT || y >= easel::SCREEN_HEIGHT) continue;
    int16_t halfWidth = sqrtf(radius * radius - dy * dy);
    int16_t x0 = max<int16_t>(centerX - halfWidth, 0);
    int16_t x1 = min<int16_t>(centerX + halfWidth, easel::SCREEN_WIDTH - 1);
    if (x0 > x1) continue;
    display.drawFastHLine(x0, y, x1 - x0 + 1, color);
    int16_t row = (y - BAR_HEIGHT) / GRAIN_SIZE;
    for (int16_t column = x0 / GRAIN_SIZE; column <= x1 / GRAIN_SIZE; column++) {
      markSolid(column, row);
    }
  }
}

// Stamps ink along a segment so fast strokes stay continuous.
void inkSegment(int16_t x0, int16_t y0, int16_t x1, int16_t y1, int16_t radius, uint16_t color) {
  float length = hypotf(x1 - x0, y1 - y0);
  int16_t steps = max<int16_t>(1, length / max<int16_t>(1, radius / 2));
  for (int16_t i = 1; i <= steps; i++) {
    float t = static_cast<float>(i) / steps;
    stampInk(x0 + (x1 - x0) * t, y0 + (y1 - y0) * t, radius, color);
  }
}

int16_t radiusForPressure(float pressure) {
  float amount = (pressure - PRESSURE_LIGHT) / (PRESSURE_HARD - PRESSURE_LIGHT);
  amount = constrain(amount, 0.0f, 1.0f);
  return lroundf(BRUSH_RADIUS_MIN + amount * (BRUSH_RADIUS_MAX - BRUSH_RADIUS_MIN));
}

// ---------- Screen ----------

void clearScene() {
  memset(solidBits, 0, sizeof(solidBits));
  display.fillRect(0, BAR_HEIGHT, easel::SCREEN_WIDTH, easel::SCREEN_HEIGHT - BAR_HEIGHT, ILI9341_BLACK);
  for (Flake &flake : flakes) {
    respawn(flake);
    flake.row = random(GRID_HEIGHT);  // start spread out over the whole sky
    flake.exactRow = flake.row;
  }
}

void drawBar(uint16_t framesPerSecond, float snowMilliseconds) {
  display.fillRect(0, 0, easel::SCREEN_WIDTH, BAR_HEIGHT, ILI9341_NAVY);
  display.setTextSize(1);
  display.setTextColor(ILI9341_WHITE);
  display.setCursor(4, 4);
  display.printf("%3u img/s  neige %.1fms  pression %4d  r%d",
                 framesPerSecond, snowMilliseconds, static_cast<int>(smoothedPressure), brushRadius);
  display.setTextColor(ILI9341_YELLOW);
  display.setCursor(easel::SCREEN_WIDTH - CLEAR_BUTTON_WIDTH + 8, 4);
  display.print("[effacer]");
}

void handleTouch() {
  easel::TouchPoint point;
  if (!easel::readTouch(point)) {
    strokeActive = false;
    touchSamples = 0;
    return;
  }
  // The very first reading of a touch is often off; wait for the second.
  if (++touchSamples < 2) return;

  if (point.y < BAR_HEIGHT) {
    if (!strokeActive && touchSamples == 2 && point.x >= easel::SCREEN_WIDTH - CLEAR_BUTTON_WIDTH) {
      clearScene();
    }
    return;
  }

  if (!strokeActive) {
    strokeActive = true;
    smoothedPressure = point.pressure;
    inkIndex = (inkIndex + 1) % (sizeof(INK_COLORS) / sizeof(INK_COLORS[0]));
    lastX = point.x;
    lastY = point.y;
  } else {
    smoothedPressure += PRESSURE_SMOOTHING * (point.pressure - smoothedPressure);
  }
  brushRadius = radiusForPressure(smoothedPressure);
  inkSegment(lastX, lastY, point.x, point.y, brushRadius, INK_COLORS[inkIndex]);
  lastX = point.x;
  lastY = point.y;
}

void setup() {
  easel::begin();
  clearScene();
  drawBar(0, 0);
}

void loop() {
  static uint32_t lastFrameMicros = micros();
  static uint32_t lastBarMillis = millis();
  static uint32_t frameCount = 0, snowMicrosTotal = 0, touchReadings = 0;

  uint32_t now = micros();
  float elapsedSeconds = min((now - lastFrameMicros) / 1e6f, 0.05f);
  lastFrameMicros = now;

  handleTouch();
  if (strokeActive) touchReadings++;

  uint32_t snowStart = micros();
  updateSnow(elapsedSeconds);
  snowMicrosTotal += micros() - snowStart;
  frameCount++;

  uint32_t barAge = millis() - lastBarMillis;
  if (barAge >= BAR_REFRESH_MS) {
    uint16_t framesPerSecond = frameCount * 1000 / barAge;
    float snowMilliseconds = snowMicrosTotal / 1000.0f / frameCount;
    drawBar(framesPerSecond, snowMilliseconds);
    Serial.printf("snow fps=%u snow_ms=%.2f touch_per_s=%lu pressure=%d radius=%d\n",
                  framesPerSecond, snowMilliseconds, touchReadings * 1000 / barAge,
                  static_cast<int>(smoothedPressure), brushRadius);
    lastBarMillis = millis();
    frameCount = snowMicrosTotal = touchReadings = 0;
  }
}
