// Cards: what the menu looks like, and where its cards are.
//
// The menu is a night sky with a title and a column of cards. The first
// cards are the games of GAMES, open or locked; the others show a "?" and
// wait for future games. This file only paints; menu.ino decides what a tap
// does.
#pragma once

#include <Easel.h>
#include <Shapes.h>

#include <Picture.h>

#include "Games.h"

// --- Tunables: texts and layout
constexpr char MENU_TITLE[] = "Les jeux de Bob";
constexpr char MENU_SUBTITLE[] = "Joyeux No\x89l !";  // \x89 = ë
constexpr char MYSTERY_TEXT[] = "Bient\x93t...";      // \x93 = ô
constexpr int8_t CARD_COUNT = 4;
constexpr int16_t CARD_LEFT = 8;
constexpr int16_t CARD_WIDTH = 224;
constexpr int16_t CARD_HEIGHT = 60;
constexpr int16_t CARD_GAP = 6;
constexpr int16_t FIRST_CARD_TOP = 50;
constexpr int16_t CARD_TEXT_LEFT = 66;    // text starts right of the picture

// --- Tunables: colours
constexpr uint16_t NIGHT = rgb(10, 18, 48);
constexpr uint16_t STAR = rgb(110, 130, 185);
constexpr uint16_t TITLE_COLOR = rgb(255, 255, 255);
constexpr uint16_t GOLD = rgb(250, 200, 40);
constexpr uint16_t PRESSED_EDGE = rgb(214, 32, 40);
constexpr uint16_t OPEN_CARD = rgb(232, 240, 252);
constexpr uint16_t OPEN_NAME = rgb(20, 40, 80);
constexpr uint16_t OPEN_SMALL = rgb(90, 105, 140);
constexpr uint16_t LOCKED_CARD = rgb(36, 46, 78);
constexpr uint16_t LOCKED_INK = rgb(150, 160, 185);
constexpr uint16_t LOCKED_BAR = rgb(60, 72, 110);
constexpr uint16_t MYSTERY_CARD = rgb(18, 28, 62);
constexpr uint16_t MYSTERY_EDGE = rgb(48, 60, 100);
constexpr uint16_t MYSTERY_INK = rgb(80, 95, 145);

static_assert(GAME_COUNT <= CARD_COUNT, "more games than cards: make the cards smaller or add a page");

constexpr int8_t NO_CARD = -1;

enum class CardLook {
  Normal,
  Pressed,  // under the stylus
  Nudged,   // locked, and just tapped: points at what opens it
};

inline int16_t cardTop(int8_t card) { return FIRST_CARD_TOP + card * (CARD_HEIGHT + CARD_GAP); }

// The card at this point of the screen, or NO_CARD.
inline int8_t cardAt(int16_t x, int16_t y) {
  for (int8_t card = 0; card < CARD_COUNT; card++) {
    if (x >= CARD_LEFT && x < CARD_LEFT + CARD_WIDTH && y >= cardTop(card) && y < cardTop(card) + CARD_HEIGHT) {
      return card;
    }
  }
  return NO_CARD;
}

// The game on this card, or nullptr for a "?" card (and for NO_CARD).
inline const Game *gameOn(int8_t card) { return card >= 0 && card < GAME_COUNT ? &GAMES[card] : nullptr; }

inline bool isOpen(const Game &game) { return !game.progress || game.progress() >= 1; }

inline void paintText(Adafruit_GFX &g, int16_t x, int16_t y, uint8_t size, uint16_t color, const char *text) {
  g.setTextSize(size);
  g.setTextColor(color);
  g.setCursor(x, y);
  g.print(text);
}

inline void paintCardEdge(Adafruit_GFX &g, int16_t top, int16_t thickness, uint16_t color) {
  for (int16_t i = 0; i < thickness; i++) {
    g.drawRoundRect(CARD_LEFT + i, top + i, CARD_WIDTH - 2 * i, CARD_HEIGHT - 2 * i, 8 - i, color);
  }
}

inline void paintPadlock(Adafruit_GFX &g, int16_t top) {
  for (int16_t i = 0; i < 3; i++) g.drawRoundRect(29 + i, top + 13 + i, 14 - 2 * i, 22 - 2 * i, 7 - i, LOCKED_INK);
  g.fillRoundRect(25, top + 26, 22, 18, 3, LOCKED_INK);
  g.fillCircle(36, top + 33, 2, LOCKED_CARD);
  g.fillRect(35, top + 34, 2, 6, LOCKED_CARD);
}

inline void paintMysteryCard(Adafruit_GFX &g, int16_t top) {
  g.fillRoundRect(CARD_LEFT, top, CARD_WIDTH, CARD_HEIGHT, 8, MYSTERY_CARD);
  paintCardEdge(g, top, 1, MYSTERY_EDGE);
  paintText(g, Picture::WIDTH / 2 - 8, top + 12, 3, MYSTERY_INK, "?");
  paintText(g, (Picture::WIDTH - strlen(MYSTERY_TEXT) * 6) / 2, top + 42, 1, MYSTERY_INK, MYSTERY_TEXT);
}

// A padlock, what to do to open the game, and a bar showing how close Bob is.
inline void paintLockedCard(Adafruit_GFX &g, int16_t top, const Game &game, CardLook look) {
  constexpr int16_t BAR_WIDTH = 150, BAR_HEIGHT = 6;
  g.fillRoundRect(CARD_LEFT, top, CARD_WIDTH, CARD_HEIGHT, 8, LOCKED_CARD);
  paintPadlock(g, top);
  paintText(g, CARD_TEXT_LEFT, top + 9, 2, LOCKED_INK, game.name);
  paintText(g, CARD_TEXT_LEFT, top + 31, 1, look == CardLook::Nudged ? GOLD : LOCKED_INK, game.howToOpen);
  g.fillRoundRect(CARD_TEXT_LEFT, top + 45, BAR_WIDTH, BAR_HEIGHT, 3, LOCKED_BAR);
  int16_t done = constrain(game.progress(), 0.0f, 1.0f) * BAR_WIDTH;
  if (done > 0) g.fillRoundRect(CARD_TEXT_LEFT, top + 45, max(done, BAR_HEIGHT), BAR_HEIGHT, 3, GOLD);
  if (look == CardLook::Nudged) paintCardEdge(g, top, 2, GOLD);
}

inline void paintOpenCard(Adafruit_GFX &g, int16_t top, const Game &game, CardLook look) {
  char small[40];
  game.describe(small, sizeof(small));
  g.fillRoundRect(CARD_LEFT, top, CARD_WIDTH, CARD_HEIGHT, 8, OPEN_CARD);
  game.paintPicture(g, top);
  paintText(g, CARD_TEXT_LEFT, top + 14, 2, OPEN_NAME, game.name);
  paintText(g, CARD_TEXT_LEFT, top + 37, 1, OPEN_SMALL, small);
  if (look == CardLook::Pressed) paintCardEdge(g, top, 3, PRESSED_EDGE);
}

// Paints one card as it is right now: open, locked or "?".
inline void paintCard(Adafruit_GFX &g, int8_t card, CardLook look = CardLook::Normal) {
  const Game *game = gameOn(card);
  if (!game) paintMysteryCard(g, cardTop(card));
  else if (isOpen(*game)) paintOpenCard(g, cardTop(card), *game, look);
  else paintLockedCard(g, cardTop(card), *game, look);
}

// Paints the whole menu: sky, title and every card.
inline void paintMenu(Adafruit_GFX &g) {
  for (int16_t y = 0; y < Picture::HEIGHT; y++) {
    for (int16_t x = 0; x < Picture::WIDTH; x++) {
      uint32_t dice = static_cast<uint32_t>(x) * 73856093u ^ static_cast<uint32_t>(y) * 19349663u;
      g.drawPixel(x, y, (dice >> 8) % 173 == 0 ? STAR : NIGHT);
    }
  }
  paintText(g, (Picture::WIDTH - strlen(MENU_TITLE) * 12) / 2, 10, 2, TITLE_COLOR, MENU_TITLE);
  paintText(g, (Picture::WIDTH - strlen(MENU_SUBTITLE) * 6) / 2, 33, 1, GOLD, MENU_SUBTITLE);
  for (int8_t card = 0; card < CARD_COUNT; card++) paintCard(g, card);
}
