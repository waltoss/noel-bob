# ESP32 drawing gadget

An ESP32 with a 2.8" touchscreen that you can code to draw things.

## Quick start

```sh
python gadget.py setup    # once per computer: installs the ESP32 toolchain and libraries
python gadget.py flash    # builds and uploads the menu with all of Bob's games
python gadget.py --help   # lists every command
```

Works on Windows, macOS and Linux. On macOS and Linux the command is usually `python3`.

Requires Python 3.8+ and [`arduino-cli`](https://arduino.github.io/arduino-cli/) (`brew install arduino-cli` on a Mac, `winget install ArduinoSA.CLI` on Windows).
Plug the board in with a USB **data** cable; the port is found automatically. If Windows does not see the board, install the driver of its USB chip (CP210x or CH340).

## Commands

All of them start with `python gadget.py`.

| Command | What it does |
|---|---|
| `build [app]` | Compile the app |
| `flash [app]` | Compile, then upload to the board |
| `monitor` | Live serial output; what you type is sent to the app |
| `run [app]` | Flash, then open the monitor |
| `log` | Restart the board and print 8 s of output, then exit (good for scripts and AI agents) |
| `screenshot` | Save what the app is drawing to `build/screenshot.png` |
| `apps` | List the apps |
| `ports` | List serial ports, and which ones look like a board |
| `clean` | Delete build output |

`app` is a folder of `apps/`; without it, the `menu` is used. Options: `--port <device>` overrides the port (`COM3`, `/dev/cu.usbserial-0001`...), `--seconds <n>` sets the `log` duration.

```sh
python gadget.py flash calibration   # another app, on its own
python gadget.py log --seconds 15
```

## Layout

```
apps/            one folder per program; each is flashed on its own
  hardware_check/  test pattern + a dot that follows the stylus
  calibration/     touch calibration (saved on the board, reused by all apps)
  snow/            falling snow that piles up on what you draw; pressure sets the brush size
  santa/           animated Santa puppet; snow lands on him, tap him to shake it off
  tower/           Bob on his rope on the CMA CGM tower: drag him, let him swing, light the windows
  ski/             Bob skis down an endless slope: steer with the stylus, dodge pines, grab gifts
  menu/            the home screen: pick a game. Holds ski and tower; the "?" cards wait for more
lib/Easel/       shared hardware layer: pins, display, touch, calibration
docs/wiring.svg  wiring diagram
gadget.py        the command that builds, flashes and watches the board
tools/           helper scripts
```

## The menu

`python gadget.py flash` puts everything on the board behind one home screen, with snow falling over it:

- **Bob au ski** is open from the start.
- **Bob à CMA-CGM** (the tower) unlocks once Bob skis 1 km in a single run (`UNLOCK_METERS` in `apps/ski/SkiGame.h`). The card shows how close his best run came.
- The two **?** cards are placeholders for future games.

Back to the menu: the Menu button after a ski run, the `<` in the top-left corner of the tower, or the board's reset button.

While the menu is showing it answers a few serial commands (type them in `python gadget.py monitor`): `u` unlocks the tower without skiing, `l` locks it again, `r` forgets the record and the unlock (a fresh start before gifting), `1` / `2` start a game.

A game that the menu can start keeps its code in a header (`apps/ski/SkiGame.h`, `apps/tower/TowerGame.h`) inside its own namespace, with a `begin()` and an `update()`. Its `.ino` just calls those, and the menu includes the same header. To add a game: write it the same way and add one entry to `GAMES` in `apps/menu/Games.h`; it takes the next `?` card.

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

Then `python gadget.py flash my_app`.

- `easel::display` is an [Adafruit GFX](https://learn.adafruit.com/adafruit-gfx-graphics-library) display: `fillCircle`, `drawLine`, `print`, and so on. The screen is 320 × 240.
- `easel::readTouch(point)` gives the stylus position in pixels, plus a rough `pressure`.
- Pins are defined in `lib/Easel/src/Pins.h`. Tunable constants sit at the top of each file.

## Editor

Every build regenerates `.vscode/c_cpp_properties.json`, so the VS Code C/C++ extension finds the ESP32 headers. If you see "cannot open source file" errors, run `python gadget.py build` once.
