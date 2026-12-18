// Skier: Bob on skis, seen from the front, built from simple shapes with a
// small photo for a head. Positions are in pixels inside his sprite.
#pragma once

#include <Adafruit_GFX.h>
#include <Shapes.h>

#include "SkiHead.h"

using easel::Point;
using easel::rgb;

namespace ski {

// --- Sprite: the small off-screen picture Bob is drawn into
constexpr int16_t SKIER_WIDTH = 48;
constexpr int16_t SKIER_HEIGHT = 96;
constexpr Point SKIER_FEET = {24, 82};

// --- Colours
constexpr uint16_t JACKET = rgb(214, 32, 40);
constexpr uint16_t FUR = rgb(255, 255, 255);
constexpr uint16_t PANTS = rgb(40, 50, 90);
constexpr uint16_t SKI = rgb(20, 60, 160);
constexpr uint16_t SKI_TIP = rgb(250, 200, 40);
constexpr uint16_t POLE = rgb(70, 70, 80);
constexpr uint16_t MITTEN = rgb(30, 120, 60);
constexpr uint16_t SHADOW = rgb(170, 190, 220);
constexpr uint16_t STARS = rgb(250, 190, 30);

struct SkierPose {
  float steer = 0;      // -1 = hard left, 0 = straight down, 1 = hard right
  float lift = 0;       // px above the snow (during a jump)
  bool crashed = false;
  float seconds = 0;    // running clock, for small animations
};

inline void drawThickLine(Adafruit_GFX &g, Point from, Point to, uint16_t color) {
  g.drawLine(from.x, from.y, to.x, to.y, color);
  g.drawLine(from.x + 1, from.y, to.x + 1, to.y, color);
}

inline void drawSkier(Adafruit_GFX &g, const SkierPose &pose) {
  using namespace easel;
  Point feet = {SKIER_FEET.x, SKIER_FEET.y - pose.lift};

  // Shadow stays on the snow, so a jump shows as a gap under the skis.
  fillEllipse(g, {SKIER_FEET.x, SKIER_FEET.y + 2}, 11 - pose.lift * 0.3f, 3, SHADOW);

  // Skis point where he is going. After a crash they lie crossed.
  for (int8_t side = -1; side <= 1; side += 2) {
    float angle = pose.crashed ? 90 + side * 55 : 90 - pose.steer * 38;
    Point middle = {feet.x + side * 5, feet.y - 2};
    Point tip = polar(middle, angle, 12), tail = polar(middle, angle + 180, 9);
    drawThickLine(g, tail, tip, SKI);
    fillDisc(g, tip, 1, SKI_TIP);
  }

  // Legs, bent a little into the turn.
  Point hips = {feet.x + pose.steer * 2, feet.y - 20};
  for (int8_t side = -1; side <= 1; side += 2) {
    fillLimb(g, {hips.x + side * 4, hips.y}, {feet.x + side * 5, feet.y - 3}, 4, 3, PANTS);
  }

  // Arms and poles.
  Point chest = {hips.x + pose.steer * 2, hips.y - 10};
  for (int8_t side = -1; side <= 1; side += 2) {
    float raise = pose.crashed ? -50 : 20 + pose.lift * -3;
    Point shoulder = {chest.x + side * 7, chest.y - 4};
    Point hand = polar(shoulder, 90 - side * (55 - raise), 11);
    if (!pose.crashed) drawThickLine(g, hand, {hand.x + side * 3, hand.y + 15}, POLE);
    fillLimb(g, shoulder, hand, 4, 3, JACKET);
    fillDisc(g, hand, 3, MITTEN);
  }

  // Santa jacket with a fur hem and a belt.
  fillEllipse(g, chest, 9, 11, JACKET);
  fillEllipseBand(g, chest, 9, 11, 8, 11, FUR);
  fillEllipseBand(g, chest, 9, 11, 3, 5, PANTS);

  // Head (photo) and Santa hat.
  int16_t headLeft = lroundf(chest.x + pose.steer * 2) - SKI_HEAD_WIDTH / 2;
  int16_t headTop = lroundf(chest.y) - 8 - SKI_HEAD_HEIGHT;
  g.fillTriangle(headLeft + 2, headTop + 3, headLeft + SKI_HEAD_WIDTH - 3, headTop + 3,
                 headLeft + 15, headTop - 11, JACKET);
  for (int16_t y = 0; y < SKI_HEAD_HEIGHT; y++) {
    for (int16_t x = 0; x < SKI_HEAD_WIDTH; x++) {
      uint16_t color = pgm_read_word(&SKI_HEAD_PIXELS[y * SKI_HEAD_WIDTH + x]);
      if (color != SKI_HEAD_TRANSPARENT) g.drawPixel(headLeft + x, headTop + y, color);
    }
  }
  // The fur gets a grey outline, or it would vanish against the snow.
  g.fillRoundRect(headLeft - 1, headTop - 1, SKI_HEAD_WIDTH + 2, 7, 3, SHADOW);
  g.fillRoundRect(headLeft, headTop, SKI_HEAD_WIDTH, 5, 2, FUR);
  fillDisc(g, {headLeft + 16.0f, headTop - 11.0f}, 4, SHADOW);
  fillDisc(g, {headLeft + 16.0f, headTop - 11.0f}, 3, FUR);

  // Seeing stars after a crash.
  if (pose.crashed) {
    for (int8_t i = 0; i < 3; i++) {
      Point star = polar({headLeft + SKI_HEAD_WIDTH / 2.0f, headTop + 2.0f}, pose.seconds * 300 + i * 120, 13);
      g.drawFastHLine(star.x - 2, star.y, 5, STARS);
      g.drawFastVLine(star.x, star.y - 2, 5, STARS);
    }
  }
}

}  // namespace ski
