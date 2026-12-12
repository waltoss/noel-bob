// Puppet: a Santa built like a paper cut-out puppet.
// Each body part is a simple shape (ellipse, circle, tapered limb) placed
// relative to a joint. Changing the numbers in a Pose moves the joints, and
// every part follows. Angles are in degrees: 0 = right, 90 = down, -90 = up.
#pragma once

#include <Adafruit_GFX.h>
#include <Shapes.h>

using namespace easel;

// --- Palette
constexpr uint16_t COAT = rgb(214, 32, 40);
constexpr uint16_t COAT_SHADE = rgb(160, 20, 30);
constexpr uint16_t FUR = rgb(255, 255, 255);
constexpr uint16_t BEARD = rgb(226, 232, 242);
constexpr uint16_t SKIN = rgb(255, 205, 170);
constexpr uint16_t CHEEK = rgb(250, 150, 140);
constexpr uint16_t NOSE = rgb(235, 110, 100);
constexpr uint16_t MOUTH = rgb(120, 20, 30);
constexpr uint16_t LEATHER = rgb(30, 26, 30);
constexpr uint16_t GOLD = rgb(250, 200, 40);
constexpr uint16_t MITTEN = rgb(30, 120, 60);

// Everything that changes from one frame to the next.
struct Pose {
  float bob = 0;          // body moving up and down, px
  float sway = 0;         // whole body shifted sideways, px (used for the shake)
  float waveAngle = 0;    // forearm of the waving arm, degrees around its rest angle
  float restArmSwing = 0; // hanging arm, degrees
  float pompomSwing = 0;  // hat tip moving sideways, px
  bool eyesClosed = false;
};

inline void drawArm(Adafruit_GFX &g, Point shoulder, float upperAngle, float forearmAngle) {
  Point elbow = polar(shoulder, upperAngle, 15);
  Point wrist = polar(elbow, forearmAngle, 13);
  fillLimb(g, shoulder, elbow, 8, 7, COAT);
  fillLimb(g, elbow, wrist, 7, 6, COAT);
  fillDisc(g, polar(wrist, forearmAngle, 8), 6, MITTEN);
  fillDisc(g, wrist, 7, FUR);  // cuff
}

// Draws Santa standing with his feet centred on `feet`.
inline void drawSanta(Adafruit_GFX &g, Point feet, const Pose &pose) {
  Point body = {feet.x + pose.sway, feet.y - 52 + pose.bob};
  Point head = {body.x + pose.sway * 0.4f, body.y - 43 + pose.bob * 0.4f};

  // Legs and boots: the boots stay planted, the legs follow the body.
  for (int8_t side = -1; side <= 1; side += 2) {
    Point boot = {feet.x + side * 15, feet.y - 7};
    fillLimb(g, {body.x + side * 12, body.y + 22}, {boot.x - side * 2, boot.y - 4}, 9, 8, COAT_SHADE);
    fillEllipse(g, boot, 13, 7, LEATHER);
  }

  // Hanging arm goes behind the coat, so it is drawn first.
  Point shoulderLeft = {body.x - 26, body.y - 15};
  Point shoulderRight = {body.x + 26, body.y - 15};
  drawArm(g, shoulderLeft, 115 + pose.restArmSwing, 95 + pose.restArmSwing);

  // Coat, fur hem, front fur strip, belt and buckle.
  fillEllipse(g, body, 33, 31, COAT);
  fillEllipse(g, {body.x, body.y + 23}, 27, 7, FUR);
  g.fillRect(lroundf(body.x) - 4, lroundf(body.y) - 26, 9, 46, FUR);
  fillEllipseBand(g, body, 33, 31, 4, 12, LEATHER);
  g.fillRect(lroundf(body.x) - 8, lroundf(body.y) + 2, 17, 13, GOLD);
  g.fillRect(lroundf(body.x) - 5, lroundf(body.y) + 5, 11, 7, LEATHER);

  // Waving arm, in front of the coat.
  drawArm(g, shoulderRight, -35, -80 + pose.waveAngle);

  // Hat cone and drooping tip, behind the head.
  Point hatTip = {head.x + 9, head.y - 41};
  Point pompom = {head.x + 31 + pose.pompomSwing, head.y - 24 + fabsf(pose.pompomSwing) * 0.3f};
  g.fillTriangle(lroundf(head.x) - 19, lroundf(head.y) - 14, lroundf(head.x) + 19, lroundf(head.y) - 14,
                 lroundf(hatTip.x), lroundf(hatTip.y), COAT);
  fillLimb(g, {head.x + 4, head.y - 30}, hatTip, 9, 6, COAT);
  fillLimb(g, hatTip, pompom, 6, 4, COAT);
  fillDisc(g, pompom, 7, FUR);

  // Head: beard behind, face, beard in front, then the features.
  fillEllipse(g, {head.x, head.y + 8}, 23, 19, BEARD);
  fillDisc(g, head, 17, SKIN);
  fillEllipse(g, {head.x, head.y + 14}, 20, 13, BEARD);
  for (int8_t i = -1; i <= 1; i++) {
    fillDisc(g, {head.x + i * 12.0f, head.y + 23 + (i == 0 ? 4 : 0)}, 7, BEARD);
  }
  for (int8_t side = -1; side <= 1; side += 2) {
    fillDisc(g, {head.x + side * 12, head.y + 2}, 4, CHEEK);
    Point eye = {head.x + side * 7, head.y - 5};
    if (pose.eyesClosed) {
      g.drawFastHLine(lroundf(eye.x) - 3, lroundf(eye.y), 6, LEATHER);
    } else {
      fillDisc(g, eye, 2, LEATHER);
    }
  }
  fillEllipse(g, {head.x, head.y + 12}, 4, 3, MOUTH);
  for (int8_t side = -1; side <= 1; side += 2) {
    fillEllipse(g, {head.x + side * 7, head.y + 8}, 8, 4, FUR);  // moustache
  }
  fillDisc(g, {head.x, head.y + 3}, 4, NOSE);

  // Fur band of the hat, over the forehead.
  g.fillRoundRect(lroundf(head.x) - 21, lroundf(head.y) - 19, 43, 10, 5, FUR);
}
