#include "Easel.h"

#include <Preferences.h>
#include <SPI.h>
#include <XPT2046_Touchscreen.h>

#include "Pins.h"

namespace easel {

Adafruit_ILI9341 display(PIN_DISPLAY_CS, PIN_DISPLAY_DC, PIN_DISPLAY_RESET);

namespace {

constexpr uint8_t LANDSCAPE = 1;  // rotation index shared by display and touch
constexpr uint8_t PORTRAIT = 0;   // display only: touch is converted in readTouch()
constexpr uint16_t RELEASE_SETTLE_MS = 250;

// Measured on this unit. Used until a calibration is saved to flash.
constexpr Calibration DEFAULT_CALIBRATION = {3975, 368, 3843, 219};

constexpr char STORAGE_NAMESPACE[] = "easel";
constexpr char STORAGE_KEY_CALIBRATION[] = "touchCal";

SPIClass touchBus(HSPI);
XPT2046_Touchscreen touchPanel(PIN_TOUCH_CS);
Preferences storage;
Calibration activeCalibration = DEFAULT_CALIBRATION;
Orientation activeOrientation = Orientation::Landscape;

void loadCalibration() {
  Calibration saved;
  if (storage.getBytesLength(STORAGE_KEY_CALIBRATION) == sizeof(saved)) {
    storage.getBytes(STORAGE_KEY_CALIBRATION, &saved, sizeof(saved));
    activeCalibration = saved;
  }
}

}  // namespace

void begin() {
  Serial.begin(SERIAL_BAUD);

  display.begin();
  display.setRotation(LANDSCAPE);
  display.fillScreen(ILI9341_BLACK);

  touchBus.begin(PIN_TOUCH_CLK, PIN_TOUCH_DO, PIN_TOUCH_DIN, PIN_TOUCH_CS);
  touchPanel.begin(touchBus);
  touchPanel.setRotation(LANDSCAPE);

  storage.begin(STORAGE_NAMESPACE);
  loadCalibration();
  Serial.printf("[easel] ready, calibration left=%d right=%d top=%d bottom=%d\n",
                activeCalibration.left, activeCalibration.right,
                activeCalibration.top, activeCalibration.bottom);
}

void setOrientation(Orientation orientation) {
  activeOrientation = orientation;
  display.setRotation(orientation == Orientation::Portrait ? PORTRAIT : LANDSCAPE);
}

bool isTouched() { return touchPanel.touched(); }

bool readRawTouch(TouchPoint &point) {
  if (!touchPanel.touched()) return false;
  TS_Point raw = touchPanel.getPoint();
  point = {raw.x, raw.y, static_cast<uint16_t>(raw.z)};
  return true;
}

bool readTouch(TouchPoint &point) {
  TouchPoint raw;
  if (!readRawTouch(raw)) return false;

  // map() also handles reversed ranges, which is how a mirrored panel shows up.
  long x = map(raw.x, activeCalibration.left, activeCalibration.right, 0, SCREEN_WIDTH - 1);
  long y = map(raw.y, activeCalibration.top, activeCalibration.bottom, 0, SCREEN_HEIGHT - 1);
  x = constrain(x, 0, SCREEN_WIDTH - 1);
  y = constrain(y, 0, SCREEN_HEIGHT - 1);
  if (activeOrientation == Orientation::Portrait) {
    // The panel is always read in landscape; turn the point a quarter turn.
    point.x = SCREEN_HEIGHT - 1 - y;
    point.y = x;
  } else {
    point.x = x;
    point.y = y;
  }
  point.pressure = raw.pressure;
  return true;
}

void waitForRelease() {
  while (touchPanel.touched()) delay(10);
  delay(RELEASE_SETTLE_MS);
}

Calibration calibration() { return activeCalibration; }

void setCalibration(const Calibration &calibration) {
  activeCalibration = calibration;
  storage.putBytes(STORAGE_KEY_CALIBRATION, &calibration, sizeof(calibration));
}

}  // namespace easel
