// Shapes: small drawing helpers shared by the apps. They draw on anything
// that speaks Adafruit GFX: the display itself or an off-screen canvas.
// Angles are in degrees: 0 = right, 90 = down, -90 = up.
#pragma once

#include <Adafruit_GFX.h>
#include <Arduino.h>

namespace easel {

// Builds a display colour (RGB565) from red, green, blue in 0..255.
constexpr uint16_t rgb(uint8_t r, uint8_t g, uint8_t b) {
  return ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3);
}

struct Point {
  float x;
  float y;
};

// The point `length` pixels away from `origin` in the direction `angleDegrees`.
inline Point polar(Point origin, float angleDegrees, float length) {
  float radians = angleDegrees * DEG_TO_RAD;
  return {origin.x + cosf(radians) * length, origin.y + sinf(radians) * length};
}

// Horizontal slices of an ellipse between two heights (relative to its centre).
inline void fillEllipseBand(Adafruit_GFX &g, Point c, float rx, float ry,
                            int16_t fromDy, int16_t toDy, uint16_t color) {
  for (int16_t dy = fromDy; dy <= toDy; dy++) {
    float k = 1 - (dy * dy) / (ry * ry);
    if (k < 0) continue;
    int16_t halfWidth = rx * sqrtf(k);
    g.drawFastHLine(lroundf(c.x) - halfWidth, lroundf(c.y) + dy, 2 * halfWidth + 1, color);
  }
}

inline void fillEllipse(Adafruit_GFX &g, Point c, float rx, float ry, uint16_t color) {
  fillEllipseBand(g, c, rx, ry, -ry, ry, color);
}

inline void fillDisc(Adafruit_GFX &g, Point c, float radius, uint16_t color) {
  g.fillCircle(lroundf(c.x), lroundf(c.y), lroundf(radius), color);
}

// A rounded limb between two joints, optionally thinner at one end.
inline void fillLimb(Adafruit_GFX &g, Point from, Point to, float radiusFrom,
                     float radiusTo, uint16_t color) {
  int16_t steps = max(1.0f, hypotf(to.x - from.x, to.y - from.y));
  for (int16_t i = 0; i <= steps; i++) {
    float t = static_cast<float>(i) / steps;
    fillDisc(g, {from.x + (to.x - from.x) * t, from.y + (to.y - from.y) * t},
             radiusFrom + (radiusTo - radiusFrom) * t, color);
  }
}

}  // namespace easel
