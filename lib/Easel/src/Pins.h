// Pin map: which ESP32 GPIO each module pin is wired to.
// The numbers match the labels printed on the board (D15 -> 15).
// Wiring diagram: docs/wiring.svg
#pragma once

#include <stdint.h>

namespace easel {

// Display, on the ESP32's default SPI bus (MOSI 23, SCK 18, MISO 19).
constexpr int8_t PIN_DISPLAY_CS = 15;
constexpr int8_t PIN_DISPLAY_DC = 2;
constexpr int8_t PIN_DISPLAY_RESET = 4;

// Touch panel, on its own second SPI bus.
constexpr int8_t PIN_TOUCH_CLK = 25;
constexpr int8_t PIN_TOUCH_CS = 26;
constexpr int8_t PIN_TOUCH_DIN = 27;  // ESP32 -> touch (MOSI)
constexpr int8_t PIN_TOUCH_DO = 14;   // touch -> ESP32 (MISO)

}  // namespace easel
