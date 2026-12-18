// Menu: the home screen of Bob's gadget. Snow falls over a column of cards;
// tap a card to start its game.
//   - "Bob au ski" is open from the start.
//   - "Bob à CMA-CGM" stays locked until Bob skis 1 km in one run.
//   - the "?" cards are waiting for future games.
// To come back here: the Menu button after a ski run, the "<" in the corner of
// the tower, or the board's reset button.
//   python gadget.py flash
//   python gadget.py screenshot   saves the menu to build/screenshot.png
//
// Serial commands while the menu is showing (type them in `python gadget.py monitor`):
//   s = screenshot   1 = start the ski   2 = start the tower
//   u = unlock the tower without skiing   l = lock it again (the record is kept)
//   r = forget everything: record and unlock (do this before wrapping the gift!)
//
// Where things are:
//   Games.h     the list of games (add a game there)
//   Cards.h     what the menu looks like
//   Picture.h   the menu's picture, kept in memory
//   Snowfall.h  the snow falling in front of it
//   menu.ino    this file: what a tap does

#include <Easel.h>

#include "Picture.h"
#include "Snowfall.h"
#include "Games.h"
#include "Cards.h"

// --- Tunables
constexpr uint16_t RELEASE_MS = 80;       // no touch for this long = the stylus was lifted
constexpr uint16_t NUDGE_MS = 700;        // how long a locked card flashes when tapped

// ---------------------------------------------------------------------------

Picture *picture = nullptr;      // the menu; deleted while a game is played
Snowfall *snow = nullptr;
const Game *playing = nullptr;   // nullptr while the menu is showing

int8_t pressedCard = NO_CARD;    // card under the stylus
int8_t nudgedCard = NO_CARD;     // locked card that was just tapped
uint32_t nudgeStartMillis = 0;

// ---------- Showing the menu ----------

void showCard(int8_t card) {
  if (card == NO_CARD) return;
  CardLook look = card == nudgedCard ? CardLook::Nudged : card == pressedCard ? CardLook::Pressed : CardLook::Normal;
  paintCard(*picture, card, look);
  picture->show(cardTop(card), cardTop(card) + CARD_HEIGHT);
}

void showMenu() {
  paintMenu(*picture);
  picture->show();
}

// Sends the menu and its snow over serial as text, for `python gadget.py screenshot`.
void sendScreenshot() {
  static uint16_t line[Picture::WIDTH];
  Serial.printf("SHOT %d %d\n", Picture::WIDTH, Picture::HEIGHT);
  for (int16_t y = 0; y < Picture::HEIGHT; y++) {
    for (int16_t x = 0; x < Picture::WIDTH; x++) line[x] = picture->pixelAt(x, y);
    snow->layOver(line, y);
    for (uint16_t pixel : line) Serial.printf("%04x", pixel);
    Serial.println();
  }
  Serial.println("END");
}

// ---------- Picking a card ----------

void setPressed(int8_t card) {
  if (card == pressedCard) return;
  int8_t previous = pressedCard;
  pressedCard = card;
  showCard(previous);
  showCard(card);
}

// From here on loop() runs the game; the menu is gone until the board restarts.
void start(const Game &game) {
  Serial.printf("menu: starting %s\n", game.name);
  delete snow;     // the games need the memory
  delete picture;
  snow = nullptr;
  picture = nullptr;
  game.begin();
  playing = &game;
}

// What a tap on a card does: an open game starts, a locked one flashes to
// point at what opens it, a "?" card does nothing.
void choose(int8_t card) {
  const Game *game = gameOn(card);
  if (!game) return;
  if (isOpen(*game)) {
    start(*game);
  } else {
    nudgedCard = card;
    nudgeStartMillis = millis();
    showCard(card);
  }
}

void endNudgeWhenDone() {
  if (nudgedCard == NO_CARD || millis() - nudgeStartMillis < NUDGE_MS) return;
  int8_t card = nudgedCard;
  nudgedCard = NO_CARD;
  showCard(card);
}

// The card under the stylus lights up; lifting the stylus picks it.
void followStylus() {
  static int8_t lastSeen = NO_CARD;
  static uint32_t lastTouchMillis = 0;
  static bool touching = false;

  easel::TouchPoint touch;
  if (easel::readTouch(touch)) {
    // The panel sometimes gives one stray reading as the stylus lands or
    // lifts, so a card only counts once it is seen twice in a row.
    int8_t card = cardAt(touch.x, touch.y);
    if (card == lastSeen) setPressed(card);
    lastSeen = card;
    lastTouchMillis = millis();
    touching = true;
  } else if (touching && millis() - lastTouchMillis > RELEASE_MS) {
    int8_t card = pressedCard;
    touching = false;
    lastSeen = NO_CARD;
    setPressed(NO_CARD);
    choose(card);
  }
}

void obeySerial() {
  if (!Serial.available()) return;
  switch (Serial.read()) {
    case 's': sendScreenshot(); return;
    case '1': choose(0); return;
    case '2': choose(1); return;
    case 'u': ski::setUnlocked(true); break;
    case 'l': ski::setUnlocked(false); break;
    case 'r': ski::resetScores(); break;
    default: return;
  }
  Serial.printf("menu: best %lu m, tower %s\n", (unsigned long)ski::bestMeters, ski::unlocked ? "unlocked" : "locked");
  showMenu();
}

void updateMenu() {
  snow->update();
  followStylus();
  endNudgeWhenDone();
  if (!playing) obeySerial();
}

void setup() {
  easel::begin();
  easel::setOrientation(easel::Orientation::Portrait);
  randomSeed(esp_random());
  ski::loadScores();

  picture = new Picture();
  snow = new Snowfall(*picture);
  showMenu();
  Serial.printf("menu: best %lu m, tower %s, free memory %lu bytes%s\n", (unsigned long)ski::bestMeters,
                ski::unlocked ? "unlocked" : "locked", (unsigned long)ESP.getFreeHeap(),
                picture->complete() ? "" : " (not enough for the whole picture!)");
}

void loop() {
  if (playing) playing->update();
  else updateMenu();
}
