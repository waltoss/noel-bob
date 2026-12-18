// Your turn: not a game, an invitation. A QR code leads to the code of this
// gadget, so that Bob can write the next game himself.
//
// It is started with yourturn::begin() and runs by calling yourturn::update()
// over and over, like the games.
#pragma once

#include <Easel.h>
#include <Picture.h>
#include <Shapes.h>
#include <qrcode.h>  // comes with the ESP32 toolchain

namespace yourturn {

using easel::display;
using easel::rgb;

// --- Tunables
constexpr char LINK[] = "https://github.com/waltoss/noel-bob";  // what the QR code opens
constexpr char TITLE[] = "A ton tour :)";
constexpr char LINE_1[] = "Tout le code de ce gadget est ici.";
constexpr char LINE_2[] = "Scanne, et invente le prochain jeu !";
constexpr int16_t CODE_TOP = 42;          // top of the white square
constexpr int16_t CODE_SIZE_MAX = 190;    // px, white margin included
constexpr int16_t CODE_MARGIN = 3;        // white squares around the code, so phones find it

constexpr uint16_t NIGHT = rgb(10, 18, 48);
constexpr uint16_t TITLE_COLOR = rgb(250, 200, 40);
constexpr uint16_t TEXT_COLOR = rgb(255, 255, 255);
constexpr uint16_t LINK_COLOR = rgb(110, 130, 185);
constexpr uint16_t CODE_DARK = rgb(0, 0, 0);
constexpr uint16_t CODE_LIGHT = rgb(255, 255, 255);
constexpr uint16_t BUTTON = rgb(250, 200, 40);
constexpr uint16_t BUTTON_TEXT = rgb(10, 18, 48);

// ---------------------------------------------------------------------------

constexpr int16_t BUTTON_LEFT = 60, BUTTON_TOP = 282, BUTTON_WIDTH = 120, BUTTON_HEIGHT = 32;
constexpr int16_t CODE_SIDE_MAX = 45;  // squares per side: enough for a link of about 100 characters

// Set by the menu app: called when the MENU button is pressed. When it is not
// set (the app flashed on its own) there is no button.
void (*backToMenu)() = nullptr;

Picture *picture = nullptr;
bool codeSquares[CODE_SIDE_MAX][CODE_SIDE_MAX];  // [y][x], true = dark
int16_t codeSide = 0;                            // squares per side; 0 = no code

void paintCentered(Adafruit_GFX &g, int16_t y, uint8_t size, uint16_t color, const char *text) {
  g.setTextSize(size);
  g.setTextColor(color);
  g.setCursor((Picture::WIDTH - strlen(text) * 6 * size) / 2, y);
  g.print(text);
}

// Works out the QR code of `text` into codeSquares. If the text is too long
// for CODE_SIDE_MAX, codeSide stays 0 and no code is shown.
void makeCode(const char *text) {
  codeSide = 0;
  esp_qrcode_config_t config = {
      // The library hands its result to a function instead of returning it.
      .display_func = [](esp_qrcode_handle_t code) {
        codeSide = esp_qrcode_get_size(code);
        for (int16_t y = 0; y < codeSide; y++) {
          for (int16_t x = 0; x < codeSide; x++) codeSquares[y][x] = esp_qrcode_get_module(code, x, y);
        }
      },
      .max_qrcode_version = (CODE_SIDE_MAX - 17) / 4,
      .qrcode_ecc_level = ESP_QRCODE_ECC_MED,
  };
  if (esp_qrcode_generate(&config, text) != ESP_OK) codeSide = 0;
}

void paintCode(Adafruit_GFX &g) {
  if (codeSide == 0) return;
  int16_t squares = codeSide + 2 * CODE_MARGIN;
  int16_t squareSize = CODE_SIZE_MAX / squares;
  int16_t size = squares * squareSize;
  int16_t left = (Picture::WIDTH - size) / 2;
  g.fillRect(left, CODE_TOP, size, size, CODE_LIGHT);
  for (int16_t y = 0; y < codeSide; y++) {
    for (int16_t x = 0; x < codeSide; x++) {
      if (!codeSquares[y][x]) continue;
      g.fillRect(left + (x + CODE_MARGIN) * squareSize, CODE_TOP + (y + CODE_MARGIN) * squareSize,
                 squareSize, squareSize, CODE_DARK);
    }
  }
}

void paintScreen(Adafruit_GFX &g) {
  g.fillScreen(NIGHT);
  paintCentered(g, 14, 2, TITLE_COLOR, TITLE);
  paintCode(g);
  paintCentered(g, CODE_TOP + CODE_SIZE_MAX + 4, 1, LINK_COLOR, LINK);  // readable too, in case the scan fails
  paintCentered(g, 252, 1, TEXT_COLOR, LINE_1);
  paintCentered(g, 265, 1, TEXT_COLOR, LINE_2);
  if (backToMenu) {
    g.fillRoundRect(BUTTON_LEFT, BUTTON_TOP, BUTTON_WIDTH, BUTTON_HEIGHT, 8, BUTTON);
    paintCentered(g, BUTTON_TOP + 9, 2, BUTTON_TEXT, "MENU");
  }
}

// Sends the screen over serial as text, for `python gadget.py screenshot`.
void sendScreenshot() {
  Serial.printf("SHOT %d %d\n", Picture::WIDTH, Picture::HEIGHT);
  for (int16_t y = 0; y < Picture::HEIGHT; y++) {
    for (int16_t x = 0; x < Picture::WIDTH; x++) Serial.printf("%04x", picture->pixelAt(x, y));
    Serial.println();
  }
  Serial.println("END");
}

// Call once, after easel::begin().
void begin() {
  easel::setOrientation(easel::Orientation::Portrait);
  makeCode(LINK);
  picture = new Picture();
  paintScreen(*picture);
  picture->show();
  Serial.printf("yourturn: showing %s (%d squares per side)\n", LINK, codeSide);
}

// Call over and over: waits for the MENU button.
void update() {
  easel::TouchPoint touch;
  bool onButton = easel::readTouch(touch) && touch.x >= BUTTON_LEFT && touch.x < BUTTON_LEFT + BUTTON_WIDTH &&
                  touch.y >= BUTTON_TOP - 6;
  if (backToMenu && onButton) {
    easel::waitForRelease();
    backToMenu();
  }
  if (Serial.available() && Serial.read() == 's') sendScreenshot();
}

}  // namespace yourturn
