// Santa: an animated Santa stands in the snow. Half of the flakes pass in
// front of him, the other half land on him and build up on his hat, shoulders
// and arms. Tap him and he shakes the snow off.
//   python gadget.py flash santa
//   python gadget.py screenshot   saves what the board is drawing to build/screenshot.png

#include <Easel.h>

#include "Puppet.h"

using easel::display;

// --- Tunables: snow
constexpr int16_t GRAIN_SIZE = 2;        // size of one snow grain, px
constexpr int16_t FLAKE_COUNT = 160;
constexpr float FALL_SPEED_MIN = 18;     // grains per second
constexpr float FALL_SPEED_MAX = 50;
constexpr uint8_t DRIFT_PERCENT = 25;    // chance to drift sideways at each step
constexpr uint16_t SKY_COLOR = rgb(8, 16, 48);
constexpr uint16_t FLAKE_COLOR = rgb(190, 200, 220);
constexpr uint16_t SNOW_COLOR = rgb(255, 255, 255);

// --- Tunables: snow sitting on Santa
constexpr float SNOW_PER_FLAKE = 1.0;    // px of snow added where a flake lands
constexpr float SNOW_ON_SANTA_MAX = 7;   // deepest the snow gets on him, px
constexpr float SHAKE_SECONDS = 0.8;
constexpr float SHAKE_MELT = 0.80;       // share of snow kept per frame while shaking

// --- Tunables: animation
constexpr uint16_t FRAME_INTERVAL_MS = 25;  // 40 frames per second
constexpr float BOB_PIXELS = 1.5;
constexpr float WAVE_DEGREES = 24;
constexpr float BLINK_EVERY_SECONDS = 3.5;
constexpr float BLINK_SECONDS = 0.12;

// --- Santa's sprite: an off-screen picture redrawn every frame, then copied
// to the screen in one go so the animation never flickers.
constexpr int16_t SPRITE_WIDTH = 128;
constexpr int16_t SPRITE_HEIGHT = 156;
constexpr int16_t SPRITE_X = 96;
constexpr int16_t SPRITE_Y = easel::SCREEN_HEIGHT - SPRITE_HEIGHT;
constexpr Point FEET = {58, SPRITE_HEIGHT - 6};

constexpr int16_t GRID_WIDTH = easel::SCREEN_WIDTH / GRAIN_SIZE;
constexpr int16_t GRID_HEIGHT = easel::SCREEN_HEIGHT / GRAIN_SIZE;

struct Flake {
  int16_t column;
  int16_t row;
  float exactRow;
  float speed;       // grains per second
  bool landsOnSanta; // false = passes in front of him
};

GFXcanvas16 sprite(SPRITE_WIDTH, SPRITE_HEIGHT);
Flake flakes[FLAKE_COUNT];
uint8_t solidBits[(GRID_WIDTH * GRID_HEIGHT + 7) / 8];  // 1 = settled snow
float snowOnSanta[SPRITE_WIDTH];                         // depth per sprite column, px
float shakeLeft = 0;                                     // seconds of shaking remaining
bool screenshotRequested = false;

// ---------- Grid ----------

bool isSolid(int16_t column, int16_t row) {
  if (column < 0 || column >= GRID_WIDTH || row >= GRID_HEIGHT) return true;
  if (row < 0) return false;
  int32_t index = row * GRID_WIDTH + column;
  return solidBits[index >> 3] & (1 << (index & 7));
}

void markSolid(int16_t column, int16_t row) {
  int32_t index = row * GRID_WIDTH + column;
  solidBits[index >> 3] |= (1 << (index & 7));
}

bool cellInSprite(int16_t column, int16_t row) {
  int16_t x = column * GRAIN_SIZE, y = row * GRAIN_SIZE;
  return x >= SPRITE_X && x < SPRITE_X + SPRITE_WIDTH && y >= SPRITE_Y;
}

// Cells under the sprite are drawn by the sprite; all others go straight to
// the screen. Call between display.startWrite() and display.endWrite().
void paintCell(int16_t column, int16_t row, uint16_t color) {
  if (cellInSprite(column, row)) return;
  display.writeFillRect(column * GRAIN_SIZE, row * GRAIN_SIZE, GRAIN_SIZE, GRAIN_SIZE, color);
}

void paintCellInSprite(int16_t column, int16_t row, uint16_t color) {
  sprite.fillRect(column * GRAIN_SIZE - SPRITE_X, row * GRAIN_SIZE - SPRITE_Y,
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

  paintCell(flake.column, flake.row, SKY_COLOR);
  flake.column = target;
  flake.row = below;
  paintCell(flake.column, flake.row, FLAKE_COLOR);
  return true;
}

void updateSnow(float elapsedSeconds) {
  display.startWrite();
  for (Flake &flake : flakes) {
    flake.exactRow += flake.speed * elapsedSeconds;
    while (flake.row < static_cast<int16_t>(flake.exactRow)) {
      if (!stepDown(flake)) break;
    }
  }
  display.endWrite();
}

// ---------- Santa ----------

Pose poseAt(float seconds) {
  Pose pose;
  pose.bob = sinf(seconds * 2.2f) * BOB_PIXELS;
  pose.waveAngle = sinf(seconds * 6.0f) * WAVE_DEGREES;
  pose.restArmSwing = sinf(seconds * 2.2f + 1.0f) * 4;
  pose.pompomSwing = sinf(seconds * 2.2f - 0.9f) * 3;
  pose.eyesClosed = fmodf(seconds, BLINK_EVERY_SECONDS) < BLINK_SECONDS;
  if (shakeLeft > 0) {
    pose.sway = sinf(seconds * 45) * 4 * (shakeLeft / SHAKE_SECONDS);
    pose.pompomSwing += pose.sway * 2;
    pose.eyesClosed = true;
  }
  return pose;
}

// Lays the accumulated snow on top of whatever Santa pixel is highest in each
// column, so it follows him as he moves.
void drawSnowOnSanta() {
  const uint16_t *pixels = sprite.getBuffer();
  for (int16_t x = 0; x < SPRITE_WIDTH; x++) {
    float left = snowOnSanta[max<int16_t>(x - 1, 0)];
    float right = snowOnSanta[min<int16_t>(x + 1, SPRITE_WIDTH - 1)];
    int16_t depth = (left + 2 * snowOnSanta[x] + right) / 4;
    if (depth < 1) continue;
    for (int16_t y = 0; y < SPRITE_HEIGHT; y++) {
      if (pixels[y * SPRITE_WIDTH + x] == SKY_COLOR) continue;
      sprite.drawFastVLine(x, y - depth, depth + 2, SNOW_COLOR);
      break;
    }
  }
}

// Flakes over the sprite either land on Santa or are drawn in front of him.
void drawFlakesInSprite() {
  const uint16_t *pixels = sprite.getBuffer();
  for (Flake &flake : flakes) {
    if (!cellInSprite(flake.column, flake.row)) continue;
    int16_t x = flake.column * GRAIN_SIZE - SPRITE_X;
    int16_t y = flake.row * GRAIN_SIZE - SPRITE_Y;
    bool overSanta = pixels[y * SPRITE_WIDTH + x] != SKY_COLOR;
    if (flake.landsOnSanta && overSanta && shakeLeft <= 0) {
      for (int16_t dx = -1; dx <= GRAIN_SIZE; dx++) {
        int16_t column = constrain(x + dx, 0, SPRITE_WIDTH - 1);
        float share = (dx < 0 || dx >= GRAIN_SIZE) ? 0.4f : 1.0f;
        snowOnSanta[column] = min(snowOnSanta[column] + SNOW_PER_FLAKE * share, SNOW_ON_SANTA_MAX);
      }
      respawn(flake);
    } else {
      paintCellInSprite(flake.column, flake.row, FLAKE_COLOR);
    }
  }
}

void drawSettledSnowInSprite() {
  for (int16_t row = SPRITE_Y / GRAIN_SIZE; row < GRID_HEIGHT; row++) {
    for (int16_t column = SPRITE_X / GRAIN_SIZE; column < (SPRITE_X + SPRITE_WIDTH) / GRAIN_SIZE; column++) {
      if (isSolid(column, row)) paintCellInSprite(column, row, SNOW_COLOR);
    }
  }
}

void renderSprite(float seconds) {
  sprite.fillScreen(SKY_COLOR);
  drawSanta(sprite, FEET, poseAt(seconds));
  drawSnowOnSanta();
  drawFlakesInSprite();
  drawSettledSnowInSprite();
  display.drawRGBBitmap(SPRITE_X, SPRITE_Y, sprite.getBuffer(), SPRITE_WIDTH, SPRITE_HEIGHT);
}

// ---------- Input ----------

void handleTouch() {
  easel::TouchPoint point;
  if (!easel::readTouch(point)) return;
  bool onSanta = point.x >= SPRITE_X && point.x < SPRITE_X + SPRITE_WIDTH && point.y >= SPRITE_Y;
  if (onSanta && shakeLeft <= 0) shakeLeft = SHAKE_SECONDS;
}

// Sends the sprite over serial as text, for `python gadget.py screenshot`.
void sendScreenshot() {
  const uint16_t *pixels = sprite.getBuffer();
  Serial.printf("SHOT %d %d\n", SPRITE_WIDTH, SPRITE_HEIGHT);
  for (int16_t y = 0; y < SPRITE_HEIGHT; y++) {
    for (int16_t x = 0; x < SPRITE_WIDTH; x++) Serial.printf("%04x", pixels[y * SPRITE_WIDTH + x]);
    Serial.println();
  }
  Serial.println("END");
}

void setup() {
  easel::begin();
  display.fillScreen(SKY_COLOR);
  for (int16_t i = 0; i < FLAKE_COUNT; i++) {
    respawn(flakes[i]);
    flakes[i].row = random(GRID_HEIGHT);  // start spread out over the whole sky
    flakes[i].exactRow = flakes[i].row;
    flakes[i].landsOnSanta = i % 2 == 0;
  }
}

void loop() {
  static uint32_t lastLoopMicros = micros();
  static uint32_t lastFrameMillis = 0, lastReportMillis = 0;
  static uint32_t frames = 0, renderMicros = 0;

  uint32_t now = micros();
  float elapsedSeconds = min((now - lastLoopMicros) / 1e6f, 0.05f);
  lastLoopMicros = now;

  handleTouch();
  updateSnow(elapsedSeconds);

  if (millis() - lastFrameMillis >= FRAME_INTERVAL_MS) {
    float frameSeconds = (millis() - lastFrameMillis) / 1000.0f;
    lastFrameMillis = millis();
    if (shakeLeft > 0) {
      shakeLeft -= frameSeconds;
      for (float &depth : snowOnSanta) depth *= SHAKE_MELT;
    }
    uint32_t start = micros();
    renderSprite(millis() / 1000.0f);
    renderMicros += micros() - start;
    frames++;
    if (screenshotRequested) {
      sendScreenshot();
      screenshotRequested = false;
    }
  }

  if (Serial.available() && Serial.read() == 's') screenshotRequested = true;

  if (millis() - lastReportMillis >= 1000) {
    Serial.printf("santa fps=%lu render_ms=%.1f\n", frames, frames ? renderMicros / 1000.0f / frames : 0);
    lastReportMillis = millis();
    frames = renderMicros = 0;
  }
}
