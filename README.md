# ESP32 drawing gadget

An ESP32 with a 2.8" touchscreen that you can code to draw things.

## Quick start

```sh
make setup    # once per computer: installs the ESP32 toolchain and libraries
make flash    # builds and uploads the default app
make help     # lists every command
```

Requires [`arduino-cli`](https://arduino.github.io/arduino-cli/) (`brew install arduino-cli`), `make` and `python3`.
Plug the board in with a USB **data** cable; the port is found automatically.

## Commands

| Command | What it does |
|---|---|
| `make build` | Compile the app |
| `make flash` | Compile, then upload to the board |
| `make monitor` | Live serial output (Ctrl-C to quit) |
| `make run` | Flash, then open the monitor |
| `make log` | Restart the board and print 8 s of output, then exit (good for scripts and AI agents) |
| `make screenshot` | Save what the app is drawing to `build/screenshot.png` (apps that answer the `s` serial command, such as `santa` and `tower`) |
| `make apps` | List the apps |
| `make ports` | List serial ports |
| `make clean` | Delete build output |

Options: `APP=<name>` picks the app, `PORT=<device>` overrides the port, `SECS=<n>` sets the `log` duration.

```sh
make flash APP=calibration
make log SECS=15
```

## Layout

```
apps/            one folder per program; each is flashed on its own
  hardware_check/  test pattern + a dot that follows the stylus
  calibration/     touch calibration (saved on the board, reused by all apps)
  snow/            falling snow that piles up on what you draw; pressure sets the brush size
  santa/           animated Santa puppet; snow lands on him, tap him to shake it off
  tower/           Bob on his rope on the CMA CGM tower: drag him, let him swing, light the windows
lib/Easel/       shared hardware layer: pins, display, touch, calibration
docs/wiring.svg  wiring diagram
tools/           helper scripts used by the Makefile
```

## Writing an app

Create `apps/my_app/my_app.ino` (the file must have the same name as its folder):

```cpp
#include <Easel.h>

void setup() {
  easel::begin();
}

void loop() {
  easel::TouchPoint point;
  if (easel::readTouch(point)) {
    easel::display.fillCircle(point.x, point.y, 3, ILI9341_CYAN);
  }
}
```

Then `make flash APP=my_app`.

- `easel::display` is an [Adafruit GFX](https://learn.adafruit.com/adafruit-gfx-graphics-library) display: `fillCircle`, `drawLine`, `print`, and so on. The screen is 320 × 240.
- `easel::readTouch(point)` gives the stylus position in pixels, plus a rough `pressure`.
- Pins are defined in `lib/Easel/src/Pins.h`. Tunable constants sit at the top of each file.

## Editor

Every build regenerates `.vscode/c_cpp_properties.json`, so the VS Code C/C++ extension finds the ESP32 headers. If you see "cannot open source file" errors, run `make build` once.
