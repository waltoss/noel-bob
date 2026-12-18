// Menu: the home screen of Bob's gadget. Snow falls over a column of cards;
// tap a card to start its game.
//   - "Bob au ski" is open from the start.
//   - "Bob à CMA-CGM" stays locked until Bob skis 1 km in one run.
//   - "A ton tour :)" stays locked until he has lit the whole tower.
//   - the "?" card is waiting for a future game.
// To come back here: the Menu button after a ski run, the "<" in the corner of
// the tower, or the board's reset button.
//   python gadget.py flash
//   python gadget.py screenshot   saves the menu to build/screenshot.png
//
// Serial commands while the menu is showing (type them in `python gadget.py monitor`):
//   s            screenshot (no Enter needed)
//   1, 2, 3      pick that card (no Enter needed)
//   unlock       open every game without playing
//   lock         lock them again (the record is kept)
//   record 850   set the ski record, in metres
//   reset        forget everything: record and unlocks (do this before wrapping the gift!)
//
// Where things are:
//   Games.h     the list of games (add a game there)
//   Cards.h     what the menu looks like
//   Snowfall.h  the snow falling in front of the menu's picture
//   menu.ino    this file: what a tap does

#include <Easel.h>

#include <Picture.h>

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

void printProgress() {
  Serial.printf("menu: best %lu m, tower %s, tower %s\n", (unsigned long)ski::bestMeters,
                ski::unlocked ? "unlocked" : "locked", tower::completed ? "completed" : "not completed");
}

// Commands that change what is saved on the board. They are whole words,
// ended by Enter: noise on the serial link (there is some right after an
// upload) can look like a stray letter, but never like "reset".
void obeyWord(const char *word) {
  if (strcmp(word, "unlock") == 0) {
    ski::setUnlocked(true);
    tower::setCompleted(true);
  } else if (strcmp(word, "lock") == 0) {
    ski::setUnlocked(false);
    tower::setCompleted(false);
  } else if (strcmp(word, "reset") == 0) {
    ski::resetScores();
    tower::setCompleted(false);
  } else if (strncmp(word, "record ", 7) == 0) {
    ski::setBest(strtoul(word + 7, nullptr, 10));
  } else {
    return;
  }
  printProgress();
  showMenu();
}

// Harmless commands are a single key, so that tools need not send Enter.
bool obeyKey(char key) {
  if (key == 's') sendScreenshot();
  else if (key >= '1' && key < '1' + GAME_COUNT) choose(key - '1');
  else return false;
  return true;
}

void obeySerial() {
  static char word[16];
  static uint8_t length = 0;
  while (picture && Serial.available()) {  // `picture` is gone once a game was picked
    char letter = Serial.read();
    if (letter == '\n' || letter == '\r') {
      word[min<uint8_t>(length, sizeof(word) - 1)] = 0;
      if (length > 0 && length < sizeof(word)) obeyWord(word);
      length = 0;
    } else if (length == 0 && obeyKey(letter)) {
      // done
    } else if (length < sizeof(word)) {
      word[length++] = letter;  // longer than any command: ignored at the next Enter
    }
  }
}

void updateMenu() {
  snow->update();
  followStylus();
  endNudgeWhenDone();
  obeySerial();
}

void setup() {
  easel::begin();
  easel::setOrientation(easel::Orientation::Portrait);
  randomSeed(esp_random());
  ski::loadScores();
  tower::loadProgress();

  picture = new Picture();
  snow = new Snowfall(*picture);
  showMenu();
  printProgress();
  Serial.printf("menu: free memory %lu bytes%s\n", (unsigned long)ESP.getFreeHeap(),
                picture->complete() ? "" : " (not enough for the whole picture!)");
}

void loop() {
  if (playing) playing->update();
  else updateMenu();
}
