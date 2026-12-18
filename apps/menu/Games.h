// Games: the list of what the menu can start. Each one opens the next: the
// ski opens the tower, the tower opens "A ton tour".
//
// To add a game: write it like the ski or the tower (a header with begin()
// and update() inside its own namespace), include it here and add one entry
// to GAMES. The menu gives it the next "?" card; nothing else has to change.
#pragma once

#include <Easel.h>
#include <Shapes.h>

#include "../ski/SkiGame.h"
#include "../tower/TowerGame.h"
#include "../your_turn/YourTurn.h"

struct Game {
  const char *name;

  // Paints the game's small picture on the left of its card. `top` is the
  // card's first row; the picture may use x from 14 to 58, 60 rows high.
  void (*paintPicture)(Adafruit_GFX &g, int16_t top);

  // Writes the small line shown under the name (26 characters at most).
  void (*describe)(char *text, size_t size);

  // How close Bob is to opening this game: 0 = nowhere, 1 or more = open.
  // nullptr for a game that is always open.
  float (*progress)();
  const char *howToOpen;  // small line shown while the game is locked

  void (*begin)();   // called once when the game is picked
  void (*update)();  // then called over and over
};

// Games come back to the menu by restarting the board: that gives all of
// their memory back, and the menu is the first thing the board shows.
inline void backToMenu() { ESP.restart(); }

// Bob's head in his Santa hat, next to a pine.
inline void paintSkiPicture(Adafruit_GFX &g, int16_t top) {
  int16_t pineX = 50, pineTop = top + 22;
  g.fillRect(pineX - 1, pineTop + 26, 3, 6, rgb(110, 70, 40));
  for (int8_t tier = 0; tier < 3; tier++) {
    int16_t tierTop = pineTop + tier * 6, bottom = pineTop + 11 + tier * 8, half = 4 + tier * 2;
    g.fillTriangle(pineX, tierTop, pineX - half, bottom, pineX + half, bottom, rgb(20, 90, 50));
    g.fillTriangle(pineX, tierTop, pineX - half, bottom, pineX, bottom, rgb(40, 130, 70));
  }

  int16_t headLeft = 16, headTop = top + 24;
  g.fillTriangle(headLeft + 2, headTop + 3, headLeft + SKI_HEAD_WIDTH - 3, headTop + 3,
                 headLeft + 15, headTop - 11, ski::JACKET);
  for (int16_t y = 0; y < SKI_HEAD_HEIGHT; y++) {
    for (int16_t x = 0; x < SKI_HEAD_WIDTH; x++) {
      uint16_t color = pgm_read_word(&SKI_HEAD_PIXELS[y * SKI_HEAD_WIDTH + x]);
      if (color != SKI_HEAD_TRANSPARENT) g.drawPixel(headLeft + x, headTop + y, color);
    }
  }
  g.fillRoundRect(headLeft - 1, headTop - 1, SKI_HEAD_WIDTH + 2, 7, 3, ski::SHADOW);
  g.fillRoundRect(headLeft, headTop, SKI_HEAD_WIDTH, 5, 2, ski::FUR);
  g.fillCircle(headLeft + 16, headTop - 11, 4, ski::SHADOW);
  g.fillCircle(headLeft + 16, headTop - 11, 3, ski::FUR);
}

// The two sails of the tower with a few lit windows, and Bob on his pink rope.
inline void paintTowerPicture(Adafruit_GFX &g, int16_t top) {
  int16_t base = top + 54;
  g.fillRect(22, top + 14, 10, base - top - 14, tower::PALETTE[tower::GLASS_LEFT]);
  g.fillRect(34, top + 8, 11, base - top - 8, tower::PALETTE[tower::GLASS_RIGHT]);
  g.fillRect(32, top + 16, 2, base - top - 16, tower::PALETTE[tower::CORE]);
  for (int16_t y = top + 11; y < base - 2; y += 4) {
    for (int16_t x = 23; x < 44; x += 3) {
      bool onGlass = x < 31 ? y > top + 15 : x > 34;
      if (onGlass && tower::scramble(x * 31 + y) % 3 == 0) {
        g.fillRect(x, y, 2, 2, tower::PALETTE[tower::LIT_WARM]);
      }
    }
  }
  g.drawLine(42, top + 8, 52, top + 34, tower::ROPE);
  g.fillCircle(52, top + 37, 4, tower::COAT);
  g.fillCircle(52, top + 31, 2, rgb(232, 180, 140));
}

// A small QR code: three corner marks and a sprinkle of squares.
inline void paintYourTurnPicture(Adafruit_GFX &g, int16_t top) {
  constexpr int16_t LEFT = 18, SIDE = 36, MARK = 14;
  constexpr uint16_t INK = rgb(20, 40, 80), PAPER = rgb(255, 255, 255);
  top += 12;
  g.fillRect(LEFT - 2, top - 2, SIDE + 4, SIDE + 4, PAPER);
  for (int16_t y = 0; y < SIDE; y += 2) {
    for (int16_t x = 0; x < SIDE; x += 2) {
      if (tower::scramble(x * 57 + y * 13) % 2) g.fillRect(LEFT + x, top + y, 2, 2, INK);
    }
  }
  for (int8_t corner = 0; corner < 3; corner++) {
    int16_t x = LEFT + (corner == 1 ? SIDE - MARK : 0), y = top + (corner == 2 ? SIDE - MARK : 0);
    g.fillRect(x - 2, y - 2, MARK + 4, MARK + 4, PAPER);
    g.fillRect(x, y, MARK, MARK, INK);
    g.fillRect(x + 2, y + 2, MARK - 4, MARK - 4, PAPER);
    g.fillRect(x + 4, y + 4, MARK - 8, MARK - 8, INK);
  }
  g.drawRect(LEFT - 3, top - 3, SIDE + 6, SIDE + 6, PAPER);
}

static_assert(ski::UNLOCK_METERS == 1000, "the tower's howToOpen text below says 1 km");

// Letters with accents are written as codes: \x85 = à, \x88 = ê, \x90 = É.
const Game GAMES[] = {
    {
        "Bob au ski",
        paintSkiPicture,
        [](char *text, size_t size) {
          if (ski::bestMeters > 0) {
            snprintf(text, size, "Record : %lu m", (unsigned long)ski::bestMeters);
          } else {
            snprintf(text, size, "\x90vite les sapins !");
          }
        },
        nullptr,
        nullptr,
        [] {
          ski::backToMenu = backToMenu;
          ski::begin();
        },
        ski::update,
    },
    {
        "Bob \x85 CMA-CGM",
        paintTowerPicture,
        [](char *text, size_t size) { snprintf(text, size, "Allume toutes les fen\x88tres"); },
        [] { return ski::unlocked ? 1.0f : static_cast<float>(ski::bestMeters) / ski::UNLOCK_METERS; },
        "1 km au ski pour l'ouvrir",
        [] {
          tower::backToMenu = backToMenu;
          tower::begin();
        },
        tower::update,
    },
    {
        "A ton tour :)",
        paintYourTurnPicture,
        [](char *text, size_t size) { snprintf(text, size, "Le code de ce gadget"); },
        [] { return tower::completed ? 1.0f : 0.0f; },
        "Allume la tour pour ouvrir",
        [] {
          yourturn::backToMenu = backToMenu;
          yourturn::begin();
        },
        yourturn::update,
    },
};

constexpr int8_t GAME_COUNT = sizeof(GAMES) / sizeof(GAMES[0]);
