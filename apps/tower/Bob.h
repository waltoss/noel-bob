// Bob: a paper cut-out puppet hanging on his rope, with a photo for a head.
// Body parts are simple shapes placed around a few joints; the numbers in a
// BobPose move them. Positions are in pixels inside Bob's sprite.
#pragma once

#include <Adafruit_GFX.h>
#include <Shapes.h>

#include "BobHead.h"
#include "BobHeadPixel.h"

using easel::Point;
using easel::rgb;

namespace tower {

// --- Tunable: true = the photo cut-out (BobHead.h), false = pixel art (BobHeadPixel.h)
constexpr bool PHOTO_HEAD = true;

// --- Sprite: the small off-screen picture Bob is drawn into
constexpr int16_t BOB_WIDTH = 88;
constexpr int16_t BOB_HEIGHT = 126;
constexpr Point BOB_ROPE_POINT = {63, 88};   // where the rope clips onto his harness
constexpr Point BOB_BODY = {38, 90};         // middle of his coat
constexpr Point BOB_HEAD_CORNER = {17, 18};  // top-left of the photo

// --- Colours
constexpr uint16_t COAT = rgb(214, 32, 40);
constexpr uint16_t COAT_SHADE = rgb(160, 20, 30);
constexpr uint16_t FUR = rgb(255, 255, 255);
constexpr uint16_t HARNESS = rgb(30, 26, 30);
constexpr uint16_t BUCKLE = rgb(250, 200, 40);
constexpr uint16_t MITTEN = rgb(30, 120, 60);
constexpr uint16_t ROPE = rgb(255, 90, 150);  // his pink rope

// Everything that changes from one frame to the next.
struct BobPose {
  float legSwing = 0;     // degrees, legs trailing behind the swing
  float tailSwing = 0;    // degrees, loose end of the rope
  float pompomSwing = 0;  // px
  float freeArmSwing = 0; // degrees
  Point grip = {63, 50};  // where his hand holds the rope
};

inline void drawHead(Adafruit_GFX &g, int16_t left, int16_t top) {
  if (PHOTO_HEAD) {
    for (int16_t y = 0; y < BOB_HEAD_HEIGHT; y++) {
      for (int16_t x = 0; x < BOB_HEAD_WIDTH; x++) {
        uint16_t color = pgm_read_word(&BOB_HEAD_PIXELS[y * BOB_HEAD_WIDTH + x]);
        if (color != BOB_HEAD_TRANSPARENT) g.drawPixel(left + x, top + y, color);
      }
    }
    return;
  }
  for (int16_t y = 0; y < BOB_ART_HEIGHT; y++) {
    for (int16_t x = 0; x < BOB_ART_WIDTH; x++) {
      char pixel = BOB_ART[y][x];
      if (pixel != '.') g.drawPixel(left + x, top + y, headArtColor(pixel));
    }
  }
}

inline void drawBob(Adafruit_GFX &g, const BobPose &pose) {
  using namespace easel;
  Point body = BOB_BODY;

  // Loose end of the rope, hanging below the harness.
  Point tailEnd = polar(BOB_ROPE_POINT, 90 + pose.tailSwing, 30);
  g.drawLine(BOB_ROPE_POINT.x, BOB_ROPE_POINT.y, tailEnd.x, tailEnd.y, ROPE);
  g.drawLine(BOB_ROPE_POINT.x + 1, BOB_ROPE_POINT.y, tailEnd.x + 1, tailEnd.y, ROPE);

  // Legs and boots.
  for (int8_t side = -1; side <= 1; side += 2) {
    Point hip = {body.x + side * 7, body.y + 11};
    Point ankle = polar(hip, 90 + pose.legSwing + side * 6, 15);
    fillLimb(g, hip, ankle, 6, 5, COAT_SHADE);
    fillEllipse(g, {ankle.x + side * 2, ankle.y + 4}, 7, 4, HARNESS);
  }

  // Free arm, behind the coat.
  Point freeShoulder = {body.x - 12, body.y - 8};
  Point freeHand = polar(freeShoulder, 125 + pose.freeArmSwing, 17);
  fillLimb(g, freeShoulder, freeHand, 5, 4, COAT);
  fillDisc(g, freeHand, 4, FUR);
  fillDisc(g, polar(freeShoulder, 125 + pose.freeArmSwing, 21), 4, MITTEN);

  // Coat with its fur hem, then the harness: belt, leg loops, buckle.
  fillEllipse(g, body, 16, 16, COAT);
  fillEllipseBand(g, {body.x, body.y + 2}, 16, 15, 10, 15, FUR);
  fillEllipseBand(g, body, 16, 16, 3, 7, HARNESS);
  g.fillRect(lroundf(body.x) - 4, lroundf(body.y) + 2, 8, 7, BUCKLE);
  g.fillRect(lroundf(body.x) - 2, lroundf(body.y) + 4, 4, 3, HARNESS);

  // Strap from the belt to the rope, with a carabiner.
  g.drawLine(body.x + 10, body.y + 4, BOB_ROPE_POINT.x, BOB_ROPE_POINT.y, HARNESS);
  g.drawLine(body.x + 10, body.y + 5, BOB_ROPE_POINT.x, BOB_ROPE_POINT.y + 1, HARNESS);
  fillDisc(g, BOB_ROPE_POINT, 3, BUCKLE);

  // Santa hat: cone and drooping tip go behind the head.
  int16_t headLeft = BOB_HEAD_CORNER.x;
  int16_t headTop = BOB_HEAD_CORNER.y + (PHOTO_HEAD ? 0 : 5);  // the art is a little shorter
  Point hatTip = {headLeft + 26.0f, headTop - 13.0f};
  Point pompom = {headLeft + 3 + pose.pompomSwing, headTop - 7 + fabsf(pose.pompomSwing) * 0.3f};
  g.fillTriangle(headLeft + 4, headTop + 6, headLeft + 39, headTop + 6, hatTip.x, hatTip.y, COAT);
  fillLimb(g, hatTip, pompom, 4, 3, COAT);
  fillDisc(g, pompom, 5, FUR);

  drawHead(g, headLeft, headTop);

  // Fur band of the hat, over the top of his hair.
  g.fillRoundRect(headLeft + 1, headTop - 1, 41, 9, 4, FUR);

  // Arm holding the rope, in front of everything.
  Point gripShoulder = {body.x + 12, body.y - 8};
  fillLimb(g, gripShoulder, pose.grip, 5, 4, COAT);
  fillDisc(g, pose.grip, 5, MITTEN);
  Point cuff = {gripShoulder.x + (pose.grip.x - gripShoulder.x) * 0.78f,
                gripShoulder.y + (pose.grip.y - gripShoulder.y) * 0.78f};
  fillDisc(g, cuff, 4, FUR);
}

}  // namespace tower
