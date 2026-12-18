// Tower: Bob, in a Santa hat, hangs on his rope in front of the CMA CGM tower
// while it snows over Marseille. Touch the screen and he follows the stylus;
// let go and he swings like a pendulum. Every window he passes lights up.
// Light (nearly) all of them for a surprise. The board's reset button starts over.
// That he did it once is kept on the board: it opens the next card of the menu.
//
// The game is started with tower::begin() and runs by calling tower::update()
// over and over.
#pragma once

#include <Easel.h>
#include <Preferences.h>

#include "Bob.h"
#include "Scene.h"

namespace tower {

using easel::display;

// --- Tunables: the rope and the swing
constexpr Point ANCHOR = {118, 22};       // where the rope hangs from, on the roof crane
constexpr float ROPE_MIN = 72;            // shortest and longest rope, px
constexpr float ROPE_MAX = 252;
constexpr float ROPE_START = 150;
constexpr float MAX_SWING = 1.15;         // radians away from straight down (about 66 degrees)
constexpr float GRAVITY = 1100;           // px per second squared: higher = faster swing
constexpr float DAMPING = 0.35;           // higher = the swing dies out sooner
constexpr float DRAG_FOLLOW = 0.30;       // how quickly Bob follows the stylus (0..1)
constexpr float GUST_EVERY_SECONDS = 5;   // a little wind when he hangs still
constexpr float GUST_STRENGTH = 0.30;
constexpr int16_t ROPE_THICKNESS = 2;

// --- Tunables: lighting windows
constexpr int16_t LIGHT_REACH = 14;       // px around Bob's body
constexpr uint8_t PERCENT_TO_WIN = 80;
constexpr char WIN_MESSAGE[] = "JOYEUX NOEL BOB !";

// --- Tunables: snow
constexpr int16_t GRAIN_SIZE = 2;
constexpr int16_t FLAKE_COUNT = 140;
constexpr float FALL_SPEED_MIN = 18;      // grains per second
constexpr float FALL_SPEED_MAX = 50;
constexpr uint8_t DRIFT_PERCENT = 25;
constexpr uint16_t FLAKE_COLOR = rgb(200, 210, 230);
constexpr uint16_t SNOW_COLOR = rgb(255, 255, 255);
constexpr float SNOW_ON_BOB_MAX = 6;      // px
constexpr float SNOW_ON_ROOF_MAX = 5;     // px
constexpr float SHAKE_OFF_SPEED = 1.3;    // swing faster than this and the snow flies off
constexpr float SHAKE_MELT = 0.85;

constexpr int16_t MENU_CORNER = 26;       // px: touching this top-left corner goes back to the menu

constexpr uint16_t FRAME_INTERVAL_MS = 25;  // 40 frames per second

// ---------------------------------------------------------------------------

constexpr uint16_t SEE_THROUGH = BOB_HEAD_TRANSPARENT;  // sprite pixels showing the background
constexpr int16_t GRID_WIDTH = SCENE_WIDTH / GRAIN_SIZE;
constexpr int16_t GRID_HEIGHT = SCENE_HEIGHT / GRAIN_SIZE;

struct Rect {
  int16_t x, y, w, h;
  bool contains(int16_t px, int16_t py) const { return px >= x && px < x + w && py >= y && py < y + h; }
};

struct Flake {
  int16_t column;
  int16_t row;
  float exactRow;
  float speed;
  bool settles;  // false = stays in front of everything
};

GFXcanvas16 sprite(BOB_WIDTH, BOB_HEIGHT);
Rect spriteRect = {0, 0, BOB_WIDTH, BOB_HEIGHT};  // where the sprite is on screen

float angle = 0.5;          // radians, 0 = hanging straight down
float angularSpeed = 0;     // radians per second
float ropeLength = ROPE_START;
Point ropeEnd;              // Bob's harness, on screen

int16_t ropeStart[SCENE_HEIGHT];   // rope drawn on each screen row: first x and width
uint8_t ropeWidth[SCENE_HEIGHT];

Flake flakes[FLAKE_COUNT];
float snowOnBob[BOB_WIDTH];
float snowOnRoof[SCENE_WIDTH];
bool won = false;
bool screenshotRequested = false;

// Set by the menu app: called when the "<" in the top-left corner is touched,
// or the big MENU button shown once all windows are lit. When it is not set
// (the game flashed on its own) there is neither.
void (*backToMenu)() = nullptr;
constexpr Rect MENU_BUTTON = {60, 284, 120, 32};

Preferences progress;
bool completed = false;  // has he ever lit the whole tower?

// Reads from the board's memory whether the tower was ever completed.
void loadProgress() {
  progress.begin("tower");
  completed = progress.getBool("completed", false);
}

// Remembers (or forgets) that the tower was completed.
void setCompleted(bool done) {
  progress.begin("tower");
  progress.putBool("completed", done);
  completed = done;
}

// Later: return the board's tilt (radians) from the accelerometer here, and
// Bob will swing when the board is tilted.
float tiltAngle() { return 0; }

// ---------- Repairing the screen from the background ----------
// All of these must be called between display.startWrite() and endWrite().

void restoreBackground(int16_t x, int16_t y, int16_t w, int16_t h) {
  static uint16_t line[SCENE_WIDTH];
  if (x < 0) w += x, x = 0;
  if (y < 0) h += y, y = 0;
  w = min<int16_t>(w, SCENE_WIDTH - x);
  h = min<int16_t>(h, SCENE_HEIGHT - y);
  if (w <= 0 || h <= 0) return;
  display.setAddrWindow(x, y, w, h);
  for (int16_t row = y; row < y + h; row++) {
    const uint8_t *inks = &backgroundAt(x, row);
    for (int16_t i = 0; i < w; i++) line[i] = PALETTE[inks[i]];
    display.writePixels(line, w);
  }
}

// Same, but leaves the part covered by `hole` alone (Bob's sprite draws that).
void restoreBackgroundAround(Rect area, const Rect &hole) {
  int16_t top = max(area.y, hole.y);
  int16_t bottom = min<int16_t>(area.y + area.h, hole.y + hole.h);
  int16_t left = max(area.x, hole.x);
  int16_t right = min<int16_t>(area.x + area.w, hole.x + hole.w);
  if (top >= bottom || left >= right) {
    restoreBackground(area.x, area.y, area.w, area.h);
    return;
  }
  restoreBackground(area.x, area.y, area.w, top - area.y);                       // above
  restoreBackground(area.x, bottom, area.w, area.y + area.h - bottom);           // below
  restoreBackground(area.x, top, left - area.x, bottom - top);                   // left
  restoreBackground(right, top, area.x + area.w - right, bottom - top);          // right
}

// ---------- Rope ----------

// The piece of rope on screen row y: first pixel and width (0 = none).
void ropeSpanAt(int16_t y, int16_t &x, int16_t &w) {
  w = 0;
  if (y < ANCHOR.y || y >= ropeEnd.y) return;
  float slope = (ropeEnd.x - ANCHOR.x) / (ropeEnd.y - ANCHOR.y);
  float xa = ANCHOR.x + slope * (y - ANCHOR.y);
  float xb = xa + slope;
  x = lroundf(min(xa, xb));
  w = lroundf(max(xa, xb)) - x + ROPE_THICKNESS;
}

// Cuts a row's span so it stays on screen and outside the sprite.
void clipSpan(int16_t y, int16_t &x, int16_t &w) {
  int16_t end = min<int16_t>(x + w, SCENE_WIDTH);
  x = max<int16_t>(x, 0);
  if (y >= spriteRect.y && y < spriteRect.y + spriteRect.h) {
    if (x < spriteRect.x) end = min(end, spriteRect.x);
    else x = max<int16_t>(x, spriteRect.x + spriteRect.w);
  }
  w = max<int16_t>(end - x, 0);
}

void drawRopeOnScreen() {
  for (int16_t y = 0; y < SCENE_HEIGHT; y++) {
    int16_t x, w;
    ropeSpanAt(y, x, w);
    if (w) clipSpan(y, x, w);
    if (ropeWidth[y] && (ropeStart[y] != x || ropeWidth[y] != w)) {
      restoreBackgroundAround({ropeStart[y], y, ropeWidth[y], 1}, spriteRect);
    }
    if (w) display.writeFillRect(x, y, w, 1, ROPE);
    ropeStart[y] = x;
    ropeWidth[y] = w;
  }
}

// Inside the sprite the rope goes behind Bob: only see-through pixels get it.
void drawRopeInSprite() {
  uint16_t *pixels = sprite.getBuffer();
  for (int16_t row = 0; row < BOB_HEIGHT; row++) {
    int16_t x, w;
    ropeSpanAt(spriteRect.y + row, x, w);
    for (int16_t i = x - spriteRect.x; i < x - spriteRect.x + w; i++) {
      if (i < 0 || i >= BOB_WIDTH) continue;
      uint16_t &pixel = pixels[row * BOB_WIDTH + i];
      if (pixel == SEE_THROUGH) pixel = ROPE;
    }
  }
}

// ---------- Snow ----------

bool cellInSprite(int16_t column, int16_t row) {
  return spriteRect.contains(column * GRAIN_SIZE, row * GRAIN_SIZE);
}

void respawn(Flake &flake) {
  flake.column = random(GRID_WIDTH);
  flake.row = 0;
  flake.exactRow = 0;
  flake.speed = FALL_SPEED_MIN + random(1000) / 1000.0f * (FALL_SPEED_MAX - FALL_SPEED_MIN);
}

// Adds snow on the roof at column x. Returns false if this column has no roof.
bool landOnRoof(int16_t x, int16_t y) {
  int16_t roof = roofAt(x);
  if (roof < 0) return false;
  int16_t depth = snowOnRoof[x];
  if (y + GRAIN_SIZE < roof - depth || y > roof) return false;
  for (int16_t column = x; column < x + GRAIN_SIZE; column++) {
    if (roofAt(column) != roof) continue;
    snowOnRoof[column] = min(snowOnRoof[column] + 0.5f, SNOW_ON_ROOF_MAX);
    int16_t newDepth = snowOnRoof[column];
    if (newDepth == 0) continue;
    background->drawFastVLine(column, roof - newDepth, newDepth, SNOW);
    restoreBackgroundAround({column, static_cast<int16_t>(roof - newDepth), 1, newDepth}, spriteRect);
  }
  return true;
}

void stepDown(Flake &flake) {
  int16_t x = flake.column * GRAIN_SIZE, y = flake.row * GRAIN_SIZE;
  bool hidden = cellInSprite(flake.column, flake.row);
  if (!hidden) restoreBackground(x, y, GRAIN_SIZE, GRAIN_SIZE);

  if (flake.row + 1 >= GRID_HEIGHT || (flake.settles && !hidden && landOnRoof(x, y))) {
    respawn(flake);
    return;
  }
  if (random(100) < DRIFT_PERCENT) {
    flake.column = constrain(flake.column + (random(2) ? 1 : -1), 0, GRID_WIDTH - 1);
  }
  flake.row++;
  if (!cellInSprite(flake.column, flake.row)) {
    display.writeFillRect(flake.column * GRAIN_SIZE, flake.row * GRAIN_SIZE, GRAIN_SIZE, GRAIN_SIZE, FLAKE_COLOR);
  }
}

void updateSnow(float elapsedSeconds) {
  display.startWrite();
  for (Flake &flake : flakes) {
    flake.exactRow += flake.speed * elapsedSeconds;
    int16_t targetRow = flake.exactRow;
    while (flake.row < targetRow && flake.row != 0) stepDown(flake);
    if (flake.row == 0 && targetRow > 0) stepDown(flake);
  }
  display.endWrite();
}

// Lays the snow that landed on Bob on top of his highest pixel in each column.
void drawSnowOnBob() {
  const uint16_t *pixels = sprite.getBuffer();
  for (int16_t x = 0; x < BOB_WIDTH; x++) {
    float left = snowOnBob[max<int16_t>(x - 1, 0)];
    float right = snowOnBob[min<int16_t>(x + 1, BOB_WIDTH - 1)];
    int16_t depth = (left + 2 * snowOnBob[x] + right) / 4;
    if (depth < 1) continue;
    for (int16_t y = 0; y < BOB_HEIGHT; y++) {
      if (pixels[y * BOB_WIDTH + x] == SEE_THROUGH) continue;
      sprite.drawFastVLine(x, y - depth, depth + 2, SNOW_COLOR);
      break;
    }
  }
}

// Flakes over the sprite either land on Bob or are drawn in front of him.
void drawFlakesInSprite() {
  const uint16_t *pixels = sprite.getBuffer();
  bool shaking = fabsf(angularSpeed) > SHAKE_OFF_SPEED;
  for (Flake &flake : flakes) {
    if (!cellInSprite(flake.column, flake.row)) continue;
    int16_t x = flake.column * GRAIN_SIZE - spriteRect.x;
    int16_t y = flake.row * GRAIN_SIZE - spriteRect.y;
    bool overBob = pixels[y * BOB_WIDTH + x] != SEE_THROUGH;
    if (flake.settles && overBob && !shaking) {
      for (int16_t dx = -1; dx <= GRAIN_SIZE; dx++) {
        int16_t column = constrain(x + dx, 0, BOB_WIDTH - 1);
        float share = (dx < 0 || dx >= GRAIN_SIZE) ? 0.4f : 1.0f;
        snowOnBob[column] = min(snowOnBob[column] + share, SNOW_ON_BOB_MAX);
      }
      respawn(flake);
    } else {
      sprite.fillRect(x, y, GRAIN_SIZE, GRAIN_SIZE, FLAKE_COLOR);
    }
  }
}

// ---------- Windows ----------

void drawCounter() {
  background->fillRect(0, SCENE_HEIGHT - 10, 60, 10, SEA);
  background->setTextColor(HUD);
  background->setCursor(3, SCENE_HEIGHT - 9);
  background->printf("%d/%d", windowLitCount, windowTotal);
  restoreBackgroundAround({0, SCENE_HEIGHT - 10, 60, 10}, spriteRect);
}

void celebrate() {
  won = true;
  for (int16_t id = 0; id < WINDOW_ID_COUNT; id++) {
    if (getBit(windowExists, id)) setBit(windowLit, id);
  }
  windowLitCount = windowTotal;
  drawTower(0, 0, SCENE_WIDTH, SCENE_HEIGHT);
  background->setTextSize(2);
  background->setTextColor(MESSAGE);
  background->setCursor((SCENE_WIDTH - strlen(WIN_MESSAGE) * 12) / 2, 2);
  background->print(WIN_MESSAGE);
  if (backToMenu) {
    background->fillRoundRect(MENU_BUTTON.x, MENU_BUTTON.y, MENU_BUTTON.w, MENU_BUTTON.h, 8, MESSAGE);
    background->setTextColor(CORE);
    background->setCursor(MENU_BUTTON.x + MENU_BUTTON.w / 2 - 24, MENU_BUTTON.y + 9);
    background->print("MENU");
  }
  background->setTextSize(1);
  setCompleted(true);
  restoreBackgroundAround({0, 0, SCENE_WIDTH, SCENE_HEIGHT}, spriteRect);
  memset(ropeWidth, 0, sizeof(ropeWidth));  // the rope was wiped too: draw it all again
  Serial.println("tower: all windows lit!");
}

// Lights the windows around Bob's body.
void lightWindowsNearBob() {
  if (won) return;
  int16_t bodyX = spriteRect.x + BOB_BODY.x, bodyY = spriteRect.y + BOB_BODY.y;
  bool changed = false;
  for (int16_t dy = -LIGHT_REACH; dy <= LIGHT_REACH; dy += LIGHT_REACH) {
    for (int16_t dx = -LIGHT_REACH; dx <= LIGHT_REACH; dx += LIGHT_REACH) {
      WindowCell cell;
      int16_t x = bodyX + dx, y = bodyY + dy;
      if (!windowAt(x, y, cell) || getBit(windowLit, cell.id)) continue;
      setBit(windowLit, cell.id);
      windowLitCount++;
      changed = true;
      Rect area = {static_cast<int16_t>(x - 15), static_cast<int16_t>(y - FLOOR_HEIGHT), 31, 2 * FLOOR_HEIGHT + 1};
      drawTower(area.x, area.y, area.w, area.h);
      restoreBackgroundAround(area, spriteRect);
    }
  }
  if (!changed) return;
  if (windowLitCount * 100 >= windowTotal * PERCENT_TO_WIN) celebrate();
  drawCounter();
}

// ---------- Bob ----------

void updateSwing(float seconds) {
  static float sinceGust = 0;
  static bool wasTouching = false;
  easel::TouchPoint touch;
  bool touching = easel::readTouch(touch);
  // Only a fresh touch in the corner counts, not dragging Bob through it.
  if (touching && !wasTouching && backToMenu) {
    bool onCorner = touch.x < MENU_CORNER && touch.y < MENU_CORNER;
    if (onCorner || (won && MENU_BUTTON.contains(touch.x, touch.y))) backToMenu();
  }
  wasTouching = touching;
  if (touching) {
    // The stylus holds Bob by the harness.
    float dx = touch.x - ANCHOR.x, dy = max(touch.y - ANCHOR.y, 1.0f);
    float targetAngle = constrain(atan2f(dx, dy), -MAX_SWING, MAX_SWING);
    float targetLength = constrain(hypotf(dx, dy), ROPE_MIN, ROPE_MAX);
    float previousAngle = angle;
    angle += (targetAngle - angle) * DRAG_FOLLOW;
    ropeLength += (targetLength - ropeLength) * DRAG_FOLLOW;
    angularSpeed = 0.5f * angularSpeed + 0.5f * (angle - previousAngle) / seconds;
    sinceGust = 0;
  } else {
    // A pendulum: gravity pulls him back to the middle, friction slows him.
    float pull = -(GRAVITY / ropeLength) * sinf(angle - tiltAngle());
    angularSpeed += (pull - DAMPING * angularSpeed) * seconds;
    angle += angularSpeed * seconds;
    if (fabsf(angle) > MAX_SWING) {
      angle = constrain(angle, -MAX_SWING, MAX_SWING);
      angularSpeed = 0;
    }
    sinceGust += seconds;
    if (sinceGust > GUST_EVERY_SECONDS && fabsf(angularSpeed) < 0.15f) {
      angularSpeed += random(2) ? GUST_STRENGTH : -GUST_STRENGTH;
      sinceGust = 0;
    }
  }
  ropeEnd = {ANCHOR.x + sinf(angle) * ropeLength, ANCHOR.y + cosf(angle) * ropeLength};
}

BobPose currentPose() {
  BobPose pose;
  float lag = constrain(-angularSpeed * 22, -40.0f, 40.0f);  // loose parts trail behind
  pose.legSwing = lag;
  pose.tailSwing = lag * 1.3f;
  pose.pompomSwing = constrain(angularSpeed * 3, -5.0f, 5.0f);
  pose.freeArmSwing = lag * 0.6f + sinf(millis() / 400.0f) * 6;
  // His hand holds the rope a little above his head height.
  float gripDistance = 34;
  pose.grip = {BOB_ROPE_POINT.x - sinf(angle) * gripDistance, BOB_ROPE_POINT.y - cosf(angle) * gripDistance};
  return pose;
}

void renderFrame(float seconds) {
  updateSwing(seconds);
  if (fabsf(angularSpeed) > SHAKE_OFF_SPEED) {
    for (float &depth : snowOnBob) depth *= SHAKE_MELT;
  }

  Rect previous = spriteRect;
  spriteRect.x = lroundf(ropeEnd.x - BOB_ROPE_POINT.x);
  spriteRect.y = lroundf(ropeEnd.y - BOB_ROPE_POINT.y);

  display.startWrite();
  restoreBackgroundAround(previous, spriteRect);
  lightWindowsNearBob();
  drawRopeOnScreen();
  display.endWrite();

  // Bob's sprite: drawn off-screen, then copied to the screen in one go.
  sprite.fillScreen(SEE_THROUGH);
  drawBob(sprite, currentPose());
  drawSnowOnBob();
  drawFlakesInSprite();
  drawRopeInSprite();
  uint16_t *pixels = sprite.getBuffer();
  for (int16_t y = 0; y < BOB_HEIGHT; y++) {
    int16_t screenY = spriteRect.y + y;
    if (screenY < 0 || screenY >= SCENE_HEIGHT) continue;
    for (int16_t x = 0; x < BOB_WIDTH; x++) {
      int16_t screenX = spriteRect.x + x;
      uint16_t &pixel = pixels[y * BOB_WIDTH + x];
      if (pixel == SEE_THROUGH && screenX >= 0 && screenX < SCENE_WIDTH) {
        pixel = PALETTE[backgroundAt(screenX, screenY)];
      }
    }
  }
  display.drawRGBBitmap(spriteRect.x, spriteRect.y, pixels, BOB_WIDTH, BOB_HEIGHT);
}

// ---------- Setup and loop ----------

void drawCrane() {
  background->fillRect(91, ANCHOR.y - 3, 2, LEFT_SAIL_TOP - ANCHOR.y + 3, CRANE);
  background->fillRect(91, ANCHOR.y - 3, ANCHOR.x - 89, 2, CRANE);
  background->fillRect(ANCHOR.x - 1, ANCHOR.y - 2, 3, 3, CRANE);
}

// Sends the whole screen over serial as text, for `python gadget.py screenshot`.
void sendScreenshot() {
  static uint16_t line[SCENE_WIDTH];
  const uint16_t *pixels = sprite.getBuffer();
  Serial.printf("SHOT %d %d\n", SCENE_WIDTH, SCENE_HEIGHT);
  for (int16_t y = 0; y < SCENE_HEIGHT; y++) {
    for (int16_t x = 0; x < SCENE_WIDTH; x++) line[x] = PALETTE[backgroundAt(x, y)];
    for (int16_t i = 0; i < ropeWidth[y]; i++) line[ropeStart[y] + i] = ROPE;
    for (const Flake &flake : flakes) {
      if (flake.row * GRAIN_SIZE <= y && y < (flake.row + 1) * GRAIN_SIZE) {
        for (int16_t i = 0; i < GRAIN_SIZE; i++) line[flake.column * GRAIN_SIZE + i] = FLAKE_COLOR;
      }
    }
    for (int16_t x = 0; x < SCENE_WIDTH; x++) {
      if (spriteRect.contains(x, y)) line[x] = pixels[(y - spriteRect.y) * BOB_WIDTH + (x - spriteRect.x)];
      Serial.printf("%04x", line[x]);
    }
    Serial.println();
  }
  Serial.println("END");
}

// Call once, after easel::begin().
void begin() {
  easel::setOrientation(easel::Orientation::Portrait);

  if (!buildScene()) {
    display.println("Not enough memory for the scene");
    Serial.println("tower: not enough memory for the scene");
    while (true) delay(1000);
  }
  drawCrane();
  background->setTextSize(1);
  background->setTextColor(HUD);
  background->setCursor(3, SCENE_HEIGHT - 9);
  background->printf("0/%d", windowTotal);
  if (backToMenu) {
    background->setTextSize(2);
    background->setCursor(4, 4);
    background->print("<");
    background->setTextSize(1);
  }

  display.startWrite();
  restoreBackground(0, 0, SCENE_WIDTH, SCENE_HEIGHT);
  display.endWrite();

  for (int16_t i = 0; i < FLAKE_COUNT; i++) {
    respawn(flakes[i]);
    flakes[i].row = random(1, GRID_HEIGHT);  // start spread out over the whole sky
    flakes[i].exactRow = flakes[i].row;
    flakes[i].settles = i % 2 == 0;
  }
  spriteRect.x = -BOB_WIDTH;  // off screen until the first frame places him
  Serial.printf("tower: %d windows to light, free memory %lu bytes\n", windowTotal, (unsigned long)ESP.getFreeHeap());
}

// Call over and over: moves the snow, and draws one frame when it is time.
void update() {
  static uint32_t lastLoopMicros = micros();
  static uint32_t lastFrameMillis = millis(), lastReportMillis = 0;
  static uint32_t frames = 0, renderMicros = 0;

  uint32_t now = micros();
  float elapsedSeconds = min((now - lastLoopMicros) / 1e6f, 0.05f);
  lastLoopMicros = now;
  updateSnow(elapsedSeconds);

  if (millis() - lastFrameMillis >= FRAME_INTERVAL_MS) {
    float frameSeconds = min((millis() - lastFrameMillis) / 1000.0f, 0.05f);
    lastFrameMillis = millis();
    uint32_t start = micros();
    renderFrame(frameSeconds);
    renderMicros += micros() - start;
    frames++;
    if (screenshotRequested) {
      sendScreenshot();
      screenshotRequested = false;
      lastLoopMicros = micros();
      lastFrameMillis = millis();
    }
  }

  if (Serial.available() && Serial.read() == 's') screenshotRequested = true;

  if (millis() - lastReportMillis >= 1000) {
    Serial.printf("tower fps=%lu render_ms=%.1f lit=%d/%d\n", frames,
                  frames ? renderMicros / 1000.0f / frames : 0, windowLitCount, windowTotal);
    lastReportMillis = millis();
    frames = renderMicros = 0;
  }
}

}  // namespace tower
