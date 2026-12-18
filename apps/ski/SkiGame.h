// Ski: Bob skis down an endless slope. Touch the screen and he steers towards
// the stylus. Dodge the pines and rocks, take the blue jumps, grab the gifts.
// Three falls and the run is over; the best distance is kept on the board.
//
// Going past UNLOCK_METERS in one run unlocks the next game in the menu
// (apps/menu). The game is started with ski::begin() and runs by calling
// ski::update() over and over.
//
// How it draws: the screen can slide its own picture upwards (hardware
// scrolling), so each frame only the few new rows at the bottom and Bob
// himself are drawn. That is what makes it smooth.

#pragma once

#include <Easel.h>
#include <Preferences.h>

#include "Skier.h"

namespace ski {

using easel::display;

// --- Tunables: the run
constexpr float SPEED_START = 110;        // px per second downhill
constexpr float SPEED_MAX = 290;
constexpr float SPEED_GAIN = 0.05;        // extra speed per px travelled
constexpr float STEER_SPEED_MAX = 170;    // sideways px per second
constexpr float STEER_SHARPNESS = 6;      // higher = snappier turns
constexpr uint8_t LIVES = 3;
constexpr float CRASH_SECONDS = 1.0;      // lying in the snow
constexpr float SAFE_SECONDS = 1.5;       // cannot fall again right after getting up
constexpr float JUMP_SECONDS = 0.9;
constexpr float JUMP_HEIGHT = 14;         // px
constexpr int16_t PIXELS_PER_METER = 10;
constexpr uint32_t UNLOCK_METERS = 1000;  // this far in one run unlocks the next game
constexpr float UNLOCK_NOTICE_SECONDS = 3; // how long the top strip says so

// --- Tunables: what is on the slope
constexpr int16_t GAP_EASY = 36;          // rows between obstacles at the start
constexpr int16_t GAP_HARD = 13;          // ...and far down the slope
constexpr int32_t HARD_AFTER = 12000;     // px travelled until it is at its hardest
constexpr uint8_t PERCENT_PINE = 55;
constexpr uint8_t PERCENT_ROCK = 15;
constexpr uint8_t PERCENT_JUMP = 12;      // the rest are gifts

// --- Tunables: colours
constexpr uint16_t SNOW = rgb(255, 255, 255);
constexpr uint16_t SNOW_SPECK = rgb(205, 220, 240);
constexpr uint16_t TRACK = rgb(190, 205, 228);
constexpr uint16_t HUD_BACK = rgb(20, 40, 80);
constexpr uint16_t HUD_TEXT = rgb(255, 255, 255);
constexpr uint16_t BUTTON = rgb(20, 40, 80);
constexpr uint16_t BUTTON_TEXT = rgb(255, 255, 255);

constexpr uint16_t FRAME_INTERVAL_MS = 25;  // 40 frames per second

// ---------------------------------------------------------------------------

constexpr int16_t SCREEN_W = 240;
constexpr int16_t SCREEN_H = 320;
constexpr int16_t HUD_HEIGHT = 16;                     // fixed strip at the top
constexpr int16_t SLOPE_HEIGHT = SCREEN_H - HUD_HEIGHT; // the part that scrolls
constexpr int16_t BOB_ROW = 104;                       // Bob's feet, rows below the HUD
constexpr uint16_t SEE_THROUGH = 0xF81F;
constexpr int16_t TRACK_ROWS = 512;                    // must be a power of two
constexpr int16_t NO_TRACK = -1;
constexpr int16_t OBSTACLE_MAX = 40;
constexpr int16_t BUTTON_TOP = 232, BUTTON_HEIGHT = 40;  // on the end-of-run screen
constexpr int16_t MENU_BUTTON_LEFT = 124;

enum Kind : uint8_t { PINE, ROCK, JUMP, GIFT, KIND_COUNT };
enum State : uint8_t { PLAYING, CRASHED, GAME_OVER };

struct Obstacle {
  int32_t y;      // top row, in slope rows counted from the start of the run
  int16_t x;
  Kind kind;
  bool active;
};

GFXcanvas16 sprite(SKIER_WIDTH, SKIER_HEIGHT);
GFXcanvas16 *art[KIND_COUNT];
Obstacle obstacles[OBSTACLE_MAX];
int16_t trackX[TRACK_ROWS];
Preferences scores;

State state = PLAYING;
int32_t scrollRow = 0;        // slope row shown just under the HUD
float scrollRemainder = 0;
float bobX = SCREEN_W / 2;
float sideSpeed = 0;
float speed = SPEED_START;
float stateTimer = 0;
float safeLeft = 0;
float jumpLeft = 0;
int32_t nextObstacleRow = 0;
uint8_t lives = LIVES;
uint16_t gifts = 0;
uint32_t bestMeters = 0;
int16_t spriteX = 0;
int32_t spriteRow = 0;
bool screenshotRequested = false;
bool unlocked = false;        // has he ever gone past UNLOCK_METERS?
bool unlockedThisRun = false;
float unlockNoticeLeft = 0;

// Set by the menu app: called when "Menu" is pressed after a run. When it is
// not set (the game flashed on its own) there is no Menu button.
void (*backToMenu)() = nullptr;

void drawHud();

// Reads the best distance and the unlock from the board's memory.
void loadScores() {
  scores.begin("ski");
  bestMeters = scores.getUInt("best", 0);
  unlocked = scores.getBool("unlocked", false) || bestMeters >= UNLOCK_METERS;
}

// Opens or closes the next game by hand, without skiing. Closing has no effect
// once the best distance is itself past UNLOCK_METERS.
void setUnlocked(bool open) {
  scores.begin("ski");
  if (open) scores.putBool("unlocked", true);
  else scores.remove("unlocked");
  loadScores();
}

// Sets the best distance by hand (to put back a record that was lost).
void setBest(uint32_t meters) {
  scores.begin("ski");
  scores.putUInt("best", meters);
  loadScores();
}

// Forgets them: back to a brand new board.
void resetScores() {
  scores.begin("ski");
  scores.clear();
  bestMeters = 0;
  unlocked = false;
}

// Later: return the board's tilt from the accelerometer here (-1 = left,
// 1 = right) and Bob will steer by tilting.
float tiltSteer() { return 0; }

int32_t bobRow() { return scrollRow + BOB_ROW; }
uint32_t meters() { return bobRow() / PIXELS_PER_METER; }

// ---------- Obstacle pictures ----------

void makeArt() {
  using namespace easel;
  art[PINE] = new GFXcanvas16(17, 25);
  art[ROCK] = new GFXcanvas16(15, 10);
  art[JUMP] = new GFXcanvas16(28, 9);
  art[GIFT] = new GFXcanvas16(11, 12);
  for (GFXcanvas16 *canvas : art) canvas->fillScreen(SEE_THROUGH);

  GFXcanvas16 &pine = *art[PINE];
  pine.fillRect(7, 20, 3, 5, rgb(110, 70, 40));
  for (int8_t tier = 0; tier < 3; tier++) {
    int16_t top = tier * 5, bottom = 9 + tier * 6, half = 4 + tier * 2;
    pine.fillTriangle(8, top, 8 - half, bottom, 8 + half, bottom, rgb(20, 90, 50));
    pine.fillTriangle(8, top, 8 - half, bottom, 8, bottom, rgb(40, 130, 70));
    pine.drawLine(8, top, 8 - half + 1, bottom - 1, SNOW);  // snow on the branches
  }

  GFXcanvas16 &rock = *art[ROCK];
  fillEllipse(rock, {7, 5}, 7, 4, rgb(90, 90, 100));
  fillEllipse(rock, {6, 4}, 4, 2, rgb(140, 140, 150));
  rock.drawFastHLine(4, 1, 6, rgb(170, 190, 220));

  GFXcanvas16 &jump = *art[JUMP];
  jump.fillRect(0, 0, 28, 9, rgb(50, 120, 230));
  jump.fillRect(0, 7, 28, 2, rgb(25, 60, 150));
  for (int16_t x = 3; x < 28; x += 8) {
    jump.drawLine(x, 1, x + 2, 5, SKI_TIP);
    jump.drawLine(x + 4, 1, x + 2, 5, SKI_TIP);
  }

  GFXcanvas16 &gift = *art[GIFT];
  gift.fillRect(1, 4, 9, 8, rgb(220, 40, 50));
  gift.fillRect(5, 4, 1, 8, SKI_TIP);
  gift.fillRect(1, 7, 9, 1, SKI_TIP);
  gift.drawLine(5, 3, 2, 1, SKI_TIP);
  gift.drawLine(5, 3, 8, 1, SKI_TIP);
}

// ---------- The slope, one row of pixels at a time ----------

// Copies the part of an obstacle that crosses this row into `out`.
void drawObstacleRow(const Obstacle &obstacle, int32_t row, int16_t x0, int16_t w, uint16_t *out) {
  const GFXcanvas16 &picture = *art[obstacle.kind];
  int32_t pictureRow = row - obstacle.y;
  if (pictureRow < 0 || pictureRow >= picture.height()) return;
  const uint16_t *pixels = picture.getBuffer() + pictureRow * picture.width();
  for (int16_t i = 0; i < picture.width(); i++) {
    int16_t column = obstacle.x + i - x0;
    if (column >= 0 && column < w && pixels[i] != SEE_THROUGH) out[column] = pixels[i];
  }
}

// What the slope looks like on row `row`, from x0 to x0 + w: snow, Bob's ski
// tracks, obstacles. Everything drawn on screen comes from here.
void renderSlopeRow(int32_t row, int16_t x0, int16_t w, uint16_t *out) {
  for (int16_t i = 0; i < w; i++) {
    uint32_t dice = (static_cast<uint32_t>(x0 + i) >> 1) * 73856093u ^ (static_cast<uint32_t>(row) >> 1) * 19349663u;
    out[i] = (dice >> 8) % 97 == 0 ? SNOW_SPECK : SNOW;
  }
  if (row <= bobRow() && row > bobRow() - TRACK_ROWS) {
    int16_t middle = trackX[row & (TRACK_ROWS - 1)];
    if (middle != NO_TRACK) {
      for (int16_t x : {middle - 6, middle - 5, middle + 4, middle + 5}) {
        if (x >= x0 && x < x0 + w) out[x - x0] = TRACK;
      }
    }
  }
  for (const Obstacle &obstacle : obstacles) {
    if (obstacle.active) drawObstacleRow(obstacle, row, x0, w, out);
  }
}

// The screen's memory is used like a loop: slope row N always lives on the
// same memory line, and scrolling only changes which line is shown first.
int16_t memoryLine(int32_t row) { return HUD_HEIGHT + row % SLOPE_HEIGHT; }

// Sends w x h pixels to the screen at slope position (x, row).
void writeSlope(int16_t x, int32_t row, int16_t w, int16_t h, uint16_t *pixels) {
  display.startWrite();
  while (h > 0) {
    int16_t line = memoryLine(row);
    int16_t run = min<int16_t>(h, SCREEN_H - line);  // stop at the end of the loop
    display.setAddrWindow(x, line, w, run);
    display.writePixels(pixels, static_cast<uint32_t>(w) * run);
    pixels += w * run;
    row += run;
    h -= run;
  }
  display.endWrite();
}

// Redraws a rectangle of slope from scratch.
void repairSlope(int16_t x, int32_t row, int16_t w, int16_t h) {
  static uint16_t line[SCREEN_W];
  if (x < 0) w += x, x = 0;
  w = min<int16_t>(w, SCREEN_W - x);
  if (w <= 0) return;
  for (int32_t r = max(row, scrollRow); r < row + h && r < scrollRow + SLOPE_HEIGHT; r++) {
    renderSlopeRow(r, x, w, line);
    writeSlope(x, r, w, 1, line);
  }
}

// ---------- Obstacles ----------

void spawnObstacle(int32_t row) {
  for (Obstacle &obstacle : obstacles) {
    if (obstacle.active) continue;
    uint8_t dice = random(100);
    obstacle.kind = dice < PERCENT_PINE ? PINE
                  : dice < PERCENT_PINE + PERCENT_ROCK ? ROCK
                  : dice < PERCENT_PINE + PERCENT_ROCK + PERCENT_JUMP ? JUMP : GIFT;
    obstacle.x = random(SCREEN_W - art[obstacle.kind]->width());
    obstacle.y = row;
    obstacle.active = true;
    return;
  }
}

void updateObstacles(int32_t firstNewRow) {
  for (Obstacle &obstacle : obstacles) {
    if (obstacle.active && obstacle.y + art[obstacle.kind]->height() < scrollRow) obstacle.active = false;
  }
  while (nextObstacleRow < scrollRow + SLOPE_HEIGHT) {
    spawnObstacle(max(nextObstacleRow, firstNewRow));
    float difficulty = min(1.0f, static_cast<float>(bobRow()) / HARD_AFTER);
    int16_t gap = GAP_EASY + (GAP_HARD - GAP_EASY) * difficulty;
    nextObstacleRow += random(gap / 2, gap * 3 / 2 + 1);
  }
}

void checkCollisions() {
  int16_t x = lroundf(bobX);
  for (Obstacle &obstacle : obstacles) {
    if (!obstacle.active) continue;
    const GFXcanvas16 &picture = *art[obstacle.kind];
    // Pines only hurt at the trunk; the rest can be brushed past.
    int16_t inset = obstacle.kind == PINE ? 4 : 0;
    int32_t top = obstacle.kind == PINE ? obstacle.y + 14 : obstacle.y;
    bool touching = x + 6 >= obstacle.x + inset && x - 6 <= obstacle.x + picture.width() - inset &&
                    bobRow() >= top && bobRow() - 8 <= obstacle.y + picture.height();
    if (!touching) continue;

    if (obstacle.kind == GIFT) {
      obstacle.active = false;
      gifts++;
      repairSlope(obstacle.x, obstacle.y, picture.width(), picture.height());
      drawHud();
    } else if (obstacle.kind == JUMP) {
      if (jumpLeft <= 0) jumpLeft = JUMP_SECONDS;
    } else if (jumpLeft <= 0 && safeLeft <= 0) {
      state = CRASHED;
      stateTimer = CRASH_SECONDS;
      lives--;
      sideSpeed = 0;
      drawHud();
      return;
    }
  }
}

// ---------- Screen ----------

void drawHud() {
  display.setTextSize(1);
  display.setCursor(4, 4);
  if (unlockNoticeLeft > 0) {
    display.setTextColor(SKI_TIP, HUD_BACK);
    display.printf("%-39s", "   1 km ! Nouveau jeu dans le menu !");
    return;
  }
  display.setTextColor(HUD_TEXT, HUD_BACK);
  display.printf("%4lu m  vies %d  cadeaux %-3d record %-4lu",
                 (unsigned long)meters(), lives, gifts, (unsigned long)bestMeters);
}

void drawBob(float seconds) {
  int16_t previousX = spriteX;
  int32_t previousRow = spriteRow;
  spriteX = constrain(lroundf(bobX) - static_cast<int16_t>(SKIER_FEET.x), 0, SCREEN_W - SKIER_WIDTH);
  spriteRow = bobRow() - static_cast<int32_t>(SKIER_FEET.y);

  // Repair what the sprite no longer covers: a strip above, a strip beside.
  repairSlope(previousX, previousRow, SKIER_WIDTH, spriteRow - previousRow);
  if (spriteX > previousX) repairSlope(previousX, spriteRow, spriteX - previousX, SKIER_HEIGHT);
  if (spriteX < previousX) repairSlope(spriteX + SKIER_WIDTH, spriteRow, previousX - spriteX, SKIER_HEIGHT);

  // The sprite: slope first, then Bob, then whatever stands in front of him.
  uint16_t *pixels = sprite.getBuffer();
  for (int16_t y = 0; y < SKIER_HEIGHT; y++) {
    renderSlopeRow(spriteRow + y, spriteX, SKIER_WIDTH, pixels + y * SKIER_WIDTH);
  }
  bool blinking = safeLeft > 0 && state == PLAYING && (millis() / 80) % 2;
  if (!blinking) {
    SkierPose pose;
    pose.steer = constrain(sideSpeed / STEER_SPEED_MAX, -1.0f, 1.0f);
    pose.lift = jumpLeft > 0 ? sinf(PI * (1 - jumpLeft / JUMP_SECONDS)) * JUMP_HEIGHT : 0;
    pose.crashed = state == CRASHED;
    pose.seconds = seconds;
    drawSkier(sprite, pose);
  }
  if (jumpLeft <= 0) {
    for (const Obstacle &obstacle : obstacles) {
      if (!obstacle.active || obstacle.y + art[obstacle.kind]->height() <= bobRow()) continue;
      for (int16_t y = 0; y < SKIER_HEIGHT; y++) {
        drawObstacleRow(obstacle, spriteRow + y, spriteX, SKIER_WIDTH, pixels + y * SKIER_WIDTH);
      }
    }
  }
  writeSlope(spriteX, spriteRow, SKIER_WIDTH, SKIER_HEIGHT, pixels);
}

void startRun() {
  state = PLAYING;
  scrollRow = 0;
  scrollRemainder = 0;
  bobX = SCREEN_W / 2;
  sideSpeed = jumpLeft = safeLeft = 0;
  speed = SPEED_START;
  lives = LIVES;
  gifts = 0;
  unlockedThisRun = false;
  unlockNoticeLeft = 0;
  nextObstacleRow = SLOPE_HEIGHT;  // the first screen is clear
  for (Obstacle &obstacle : obstacles) obstacle.active = false;
  for (int16_t &x : trackX) x = NO_TRACK;
  spriteX = SCREEN_W / 2 - SKIER_FEET.x;
  spriteRow = bobRow() - static_cast<int32_t>(SKIER_FEET.y);

  display.scrollTo(HUD_HEIGHT);
  display.fillRect(0, 0, SCREEN_W, HUD_HEIGHT, HUD_BACK);
  drawHud();
  repairSlope(0, 0, SCREEN_W, SLOPE_HEIGHT);
}

void drawButton(int16_t left, const char *label) {
  display.fillRoundRect(left, BUTTON_TOP, 100, BUTTON_HEIGHT, 8, BUTTON);
  display.setTextColor(BUTTON_TEXT);
  display.setTextSize(2);
  display.setCursor(left + 50 - strlen(label) * 6, BUTTON_TOP + 12);
  display.print(label);
}

void showGameOver() {
  state = GAME_OVER;
  bool record = meters() > bestMeters;
  if (record) {
    bestMeters = meters();
    scores.putUInt("best", bestMeters);
  }
  Serial.printf("ski: run over at %lu m, %d gifts, best %lu m\n",
                (unsigned long)meters(), gifts, (unsigned long)bestMeters);

  display.scrollTo(HUD_HEIGHT);  // stop scrolling so text lands where we ask
  display.fillRect(0, HUD_HEIGHT, SCREEN_W, SLOPE_HEIGHT, SNOW);
  display.setTextColor(JACKET);
  display.setTextSize(3);
  display.setCursor(48, 70);
  display.print(record ? "RECORD !" : "AIE AIE");
  display.setTextColor(HUD_BACK);
  display.setTextSize(2);
  display.setCursor(30, 130);
  display.printf("Distance %lu m", (unsigned long)meters());
  display.setCursor(30, 156);
  display.printf("Cadeaux  %d", gifts);
  display.setCursor(30, 182);
  display.printf("Record   %lu m", (unsigned long)bestMeters);
  display.setTextSize(1);
  if (backToMenu) {
    if (unlockedThisRun) {
      display.setTextColor(JACKET);
      display.setCursor(18, 210);
      display.print("Nouveau jeu d\x82" "bloqu\x82 dans le menu !");
    }
    drawButton(16, "Rejouer");
    drawButton(MENU_BUTTON_LEFT, "Menu");
  } else {
    display.setCursor(54, 250);
    display.print("Touche pour repartir");
  }
  unlockNoticeLeft = 0;
  drawHud();
  easel::waitForRelease();
}

// ---------- One frame ----------

void steer(float seconds) {
  easel::TouchPoint touch;
  float wanted = tiltSteer() * STEER_SPEED_MAX;
  if (easel::readTouch(touch)) {
    wanted = constrain((touch.x - bobX) * STEER_SHARPNESS, -STEER_SPEED_MAX, STEER_SPEED_MAX);
  }
  sideSpeed += (wanted - sideSpeed) * min(1.0f, seconds * 10);
  bobX = constrain(bobX + sideSpeed * seconds, 12.0f, SCREEN_W - 12.0f);
}

// The first time he goes far enough, the next game of the menu opens. It is
// saved straight away, so it is kept even if the board is switched off.
void checkUnlock() {
  if (unlocked || meters() < UNLOCK_METERS) return;
  unlocked = unlockedThisRun = true;
  scores.putBool("unlocked", true);
  Serial.printf("ski: %lu m reached, next game unlocked\n", (unsigned long)UNLOCK_METERS);
  if (backToMenu) {
    unlockNoticeLeft = UNLOCK_NOTICE_SECONDS;
    drawHud();
  }
}

void playFrame(float seconds) {
  if (unlockNoticeLeft > 0) {
    unlockNoticeLeft -= seconds;
    if (unlockNoticeLeft <= 0) drawHud();
  }
  if (safeLeft > 0) safeLeft -= seconds;
  if (jumpLeft > 0) jumpLeft -= seconds;

  if (state == CRASHED) {
    stateTimer -= seconds;
    if (stateTimer <= 0) {
      if (lives == 0) {
        showGameOver();
        return;
      }
      state = PLAYING;
      safeLeft = SAFE_SECONDS;
      speed = max(SPEED_START, speed * 0.6f);
    }
    drawBob(millis() / 1000.0f);
    return;
  }

  // Move down the slope by a whole number of rows.
  float previousX = bobX;
  steer(seconds);
  speed = min(SPEED_MAX, speed + SPEED_GAIN * speed * seconds);
  scrollRemainder += speed * seconds;
  int16_t rows = scrollRemainder;
  scrollRemainder -= rows;

  int32_t previousBobRow = bobRow();
  int32_t firstNewRow = scrollRow + SLOPE_HEIGHT;
  uint32_t previousMeters = meters();
  scrollRow += rows;
  for (int16_t i = 1; i <= rows; i++) {  // remember the ski tracks
    float x = previousX + (bobX - previousX) * i / rows;
    trackX[(previousBobRow + i) & (TRACK_ROWS - 1)] = jumpLeft > 0 ? NO_TRACK : lroundf(x);
  }

  updateObstacles(firstNewRow);
  display.scrollTo(memoryLine(scrollRow));
  repairSlope(0, firstNewRow, SCREEN_W, rows);  // the rows that just came into view
  checkCollisions();
  checkUnlock();
  drawBob(millis() / 1000.0f);
  if (meters() / 10 != previousMeters / 10) drawHud();
}

// Sends the whole screen over serial as text, for `python gadget.py screenshot`.
// (Rebuilt from the game's own data; the HUD text is not included.)
void sendScreenshot() {
  static uint16_t line[SCREEN_W];
  Serial.printf("SHOT %d %d\n", SCREEN_W, SCREEN_H);
  for (int16_t y = 0; y < SCREEN_H; y++) {
    if (y < HUD_HEIGHT) {
      for (uint16_t &pixel : line) pixel = HUD_BACK;
    } else {
      int32_t row = scrollRow + y - HUD_HEIGHT;
      renderSlopeRow(row, 0, SCREEN_W, line);
      if (row >= spriteRow && row < spriteRow + SKIER_HEIGHT) {
        memcpy(line + spriteX, sprite.getBuffer() + (row - spriteRow) * SKIER_WIDTH, SKIER_WIDTH * 2);
      }
    }
    for (uint16_t pixel : line) Serial.printf("%04x", pixel);
    Serial.println();
  }
  Serial.println("END");
}

// Call once, after easel::begin().
void begin() {
  easel::setOrientation(easel::Orientation::Portrait);
  display.setScrollMargins(HUD_HEIGHT, 0);
  loadScores();
  randomSeed(esp_random());
  makeArt();
  startRun();
}

// Call over and over: plays one frame when it is time.
void update() {
  static uint32_t lastFrameMillis = millis(), lastReportMillis = 0;
  static uint32_t frames = 0, renderMicros = 0;

  if (state == GAME_OVER) {
    easel::TouchPoint touch;
    if (easel::readTouch(touch)) {
      easel::waitForRelease();
      bool onMenuButton = touch.x >= MENU_BUTTON_LEFT && touch.y >= BUTTON_TOP - 10 &&
                          touch.y < BUTTON_TOP + BUTTON_HEIGHT + 10;
      if (backToMenu && onMenuButton) {
        backToMenu();
        return;
      }
      startRun();
      lastFrameMillis = millis();
    }
  } else if (millis() - lastFrameMillis >= FRAME_INTERVAL_MS) {
    float seconds = min((millis() - lastFrameMillis) / 1000.0f, 0.05f);
    lastFrameMillis = millis();
    uint32_t start = micros();
    playFrame(seconds);
    renderMicros += micros() - start;
    frames++;
    if (screenshotRequested && state != GAME_OVER) {
      sendScreenshot();
      lastFrameMillis = millis();
    }
    screenshotRequested = false;
  }

  if (Serial.available() && Serial.read() == 's') screenshotRequested = true;

  if (millis() - lastReportMillis >= 1000) {
    Serial.printf("ski fps=%lu render_ms=%.1f meters=%lu lives=%d speed=%.0f\n", frames,
                  frames ? renderMicros / 1000.0f / frames : 0, (unsigned long)meters(), lives, speed);
    lastReportMillis = millis();
    frames = renderMicros = 0;
  }
}

}  // namespace ski
