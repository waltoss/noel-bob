#!/usr/bin/env python3
"""Build, flash and watch the ESP32 drawing gadget. Works on Windows, macOS and Linux.

    python gadget.py setup         once per computer: toolchain and libraries
    python gadget.py flash         build + upload the menu with all the games
    python gadget.py flash ski     same, for another app in apps/
    python gadget.py --help        every command

(On macOS and Linux the command is usually `python3`.)

Needs arduino-cli (https://arduino.github.io/arduino-cli/) and Python 3.8+.
`setup` installs everything else, including this script's one Python
dependency (pyserial), which goes into a private .venv folder next to it.
"""
import argparse
import shutil
import struct
import subprocess
import sys
import time
import zlib
from pathlib import Path

ROOT = Path(__file__).resolve().parent
APPS = ROOT / "apps"
BUILD = ROOT / "build"
VENV = ROOT / ".venv"

DEFAULT_APP = "menu"
BAUD = 115200  # must match easel::SERIAL_BAUD

# Pinned versions, installed by `setup`.
FQBN = "esp32:esp32:esp32"
CORE = "esp32:esp32@3.3.12"
LIBRARIES = ["Adafruit ILI9341@1.7.0", "Adafruit GFX Library@1.13.0", "XPT2046_Touchscreen@1.4"]
PYSERIAL = "pyserial==3.5"

# USB vendor ids of the chips ESP32 boards use to talk to the computer:
# Silicon Labs CP210x, WCH CH340, FTDI, and Espressif's built-in USB.
BOARD_USB_VENDORS = {0x10C4, 0x1A86, 0x0403, 0x303A}


def fail(message):
    raise SystemExit(message)


# ---------- This script's own Python ----------

def venv_python():
    return VENV / ("Scripts/python.exe" if sys.platform == "win32" else "bin/python")


def continue_in_venv():
    """Runs this same command with the private Python made by `setup`, if there is one.

    That Python has pyserial; the computer's own Python usually does not, and
    on many systems it refuses to have packages installed into it.
    """
    if not venv_python().exists() or Path(sys.prefix).resolve() == VENV.resolve():
        return
    try:
        sys.exit(subprocess.call([str(venv_python()), str(Path(__file__).resolve()), *sys.argv[1:]]))
    except KeyboardInterrupt:
        sys.exit(130)


def pyserial():
    try:
        import serial
        import serial.tools.list_ports
    except ImportError:
        fail("This command needs to be set up first. Run: python gadget.py setup")
    return serial


# ---------- arduino-cli ----------

def arduino(*arguments):
    if not shutil.which("arduino-cli"):
        fail("arduino-cli not found. Install it first:\n"
             "  macOS:    brew install arduino-cli\n"
             "  Windows:  winget install ArduinoSA.CLI\n"
             "  others:   https://arduino.github.io/arduino-cli/latest/installation/")
    try:
        code = subprocess.call(["arduino-cli", *arguments], cwd=ROOT)
    except KeyboardInterrupt:
        code = 0  # Ctrl-C is how one leaves the monitor
    if code != 0:
        sys.exit(code)


def app_names():
    return sorted(folder.name for folder in APPS.iterdir() if (folder / f"{folder.name}.ino").is_file())


def check_app(app):
    if app not in app_names():
        fail(f"Unknown app '{app}'. Available: {', '.join(app_names())}")


# ---------- The board's USB link ----------

def board_ports():
    """Serial ports that look like an ESP32 board, most likely first."""
    ports = pyserial().tools.list_ports.comports()
    return sorted(port.device for port in ports if port.vid in BOARD_USB_VENDORS)


def find_port(chosen):
    if chosen:
        return chosen
    ports = board_ports()
    if not ports:
        fail("No board found. Plug it in with a USB data cable, or pass --port "
             "(see `python gadget.py ports`).")
    if len(ports) > 1:
        print(f"Several boards found ({', '.join(ports)}); using {ports[0]}. Pass --port to pick another.")
    return ports[0]


class Board:
    """The serial link to the board: text in, text out, and a restart button."""

    def __init__(self, port):
        serial = pyserial()
        self.link = serial.Serial()
        self.link.port = port
        self.link.baudrate = BAUD
        self.link.timeout = 0.02
        # The DTR and RTS lines are wired to the board's boot and reset pins.
        # They are left exactly as the computer sets them when the port opens
        # (both on, which the board ignores): changing them one after the
        # other here would restart the board.
        try:
            self.link.open()
        except serial.SerialException as error:
            fail(f"Cannot open {port}: {error}\n(Is a monitor still open on it?)")

        self.link.reset_input_buffer()

    def __enter__(self):
        return self

    def __exit__(self, *_):
        self.link.reset_input_buffer()
        self.link.close()

    def drain(self, quiet_seconds=1.5, at_most=6):
        """Reads and drops what the board is printing, until it stays quiet for a moment.

        Text left unread when the port closes is trouble: on macOS the USB
        driver can then replay it endlessly, to us and to the board, as soon
        as something is sent the next time the port is opened. Seen right
        after uploads, which is why `flash` ends with this.
        """
        deadline = time.monotonic() + at_most
        quiet_since = time.monotonic()
        while time.monotonic() < deadline and time.monotonic() - quiet_since < quiet_seconds:
            if self.read():
                quiet_since = time.monotonic()

    def restart(self):
        self.link.dtr = False  # boot pin idle: start the app, not the uploader
        self.link.rts = True   # hold reset...
        time.sleep(0.2)
        self.link.rts = False  # ...and let go

    def send(self, text):
        self.link.write(text.encode("ascii"))

    def read(self):
        """Whatever arrived since the last call, as bytes. Waits a moment if nothing did."""
        return self.link.read(65536)

    def lines(self, seconds):
        """Yields the lines of text the board prints during `seconds`."""
        pending = b""
        deadline = time.monotonic() + seconds
        while time.monotonic() < deadline:
            pending += self.read()
            while b"\n" in pending:
                line, pending = pending.split(b"\n", 1)
                yield line.decode("ascii", "replace").strip()


# ---------- Screenshots ----------
# An app that supports them answers the serial command `s` with:
#     SHOT <width> <height>
#     <one line of 4-digit hex RGB565 pixels per row>
#     END

def capture(board, timeout=60):
    """Asks the app for a screenshot. Returns (width, height, rows of hex text)."""
    width = height = None
    rows = []
    board.send("s")
    last_request = time.monotonic()
    for line in board.lines(timeout):
        if line.startswith("SHOT "):
            _, w, h = line.split()
            width, height, rows = int(w), int(h), []
        elif line == "END" and width:
            if len(rows) == height:
                return width, height, rows
            width = None  # damaged on the way: ask again
        elif width and len(line) == width * 4:
            rows.append(line)
        if width is None and time.monotonic() - last_request > 2:
            board.send("s")  # the board may have been restarting; ask again
            last_request = time.monotonic()
    fail("screenshot: no answer from the board (does this app support it?)")


def rgb565_to_rgb(value):
    r, g, b = (value >> 11) & 0x1F, (value >> 5) & 0x3F, value & 0x1F
    return bytes(((r * 255 + 15) // 31, (g * 255 + 31) // 63, (b * 255 + 15) // 31))


def write_png(path, width, height, rows, scale):
    raw = bytearray()
    for row in rows:
        pixels = [rgb565_to_rgb(int(row[i:i + 4], 16)) for i in range(0, width * 4, 4)]
        line = b"\x00" + b"".join(pixel * scale for pixel in pixels)
        raw += line * scale

    def chunk(kind, data):
        body = kind + data
        return struct.pack(">I", len(data)) + body + struct.pack(">I", zlib.crc32(body))

    header = struct.pack(">IIBBBBB", width * scale, height * scale, 8, 2, 0, 0, 0)
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_bytes(b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", header)
                     + chunk(b"IDAT", zlib.compress(bytes(raw))) + chunk(b"IEND", b""))


# ---------- Commands ----------

def setup(args):
    """Install the ESP32 toolchain and libraries (once per computer)"""
    arduino("core", "update-index")
    arduino("core", "install", CORE)
    arduino("lib", "install", *LIBRARIES)
    if not venv_python().exists():
        subprocess.check_call([sys.executable, "-m", "venv", str(VENV)])
    subprocess.check_call([str(venv_python()), "-m", "pip", "install", "--quiet",
                           "--disable-pip-version-check", PYSERIAL])
    print("Setup done. Plug the board in and run: python gadget.py flash")


def build(args):
    """Compile the app"""
    check_app(args.app)
    build_dir = BUILD / args.app
    arduino("compile", "--fqbn", FQBN, "--libraries", "lib", "--build-path", str(build_dir),
            "--warnings", "default", str(APPS / args.app))
    # Autocomplete in the editor is a nicety: it must never make a build fail.
    try:
        sys.path.insert(0, str(ROOT / "tools"))
        import ide_config
        ide_config.update(build_dir)
    except Exception as error:
        print(f"(editor config not updated: {error})")


def flash(args):
    """Compile, then upload to the board"""
    port = find_port(args.port)  # before the build: no point compiling for a board that is not there
    build(args)
    arduino("upload", "--fqbn", FQBN, "--port", port, "--input-dir", str(BUILD / args.app),
            str(APPS / args.app))
    with Board(port) as board:
        board.restart()
        board.drain()


def monitor(args):
    """Live serial output; what you type is sent to the app (Ctrl-C to quit)"""
    arduino("monitor", "--port", find_port(args.port), "--config", f"baudrate={BAUD}")


def run(args):
    """Flash, then open the monitor"""
    flash(args)
    monitor(args)


def log(args):
    """Restart the board and print a few seconds of its output, then exit (good for scripts and AI agents)"""
    with Board(find_port(args.port)) as board:
        board.restart()
        deadline = time.monotonic() + args.seconds
        while time.monotonic() < deadline:
            sys.stdout.write(board.read().decode("utf-8", "replace"))
            sys.stdout.flush()


def screenshot(args):
    """Save what the app is drawing to build/screenshot.png (apps that support it)"""
    with Board(find_port(args.port)) as board:
        width, height, rows = capture(board)
    out = Path(args.out)
    write_png(out, width, height, rows, args.scale)
    print(f"screenshot: saved {out} ({width}x{height}, enlarged x{args.scale})")


def apps(args):
    """List the apps"""
    for name in app_names():
        print(f"  {name}{'   (default)' if name == DEFAULT_APP else ''}")


def ports(args):
    """List the serial ports, and which ones look like a board"""
    likely = board_ports()
    for port in sorted(pyserial().tools.list_ports.comports(), key=lambda port: port.device):
        mark = "<- board" if port.device in likely else ""
        print(f"  {port.device:28} {port.description}  {mark}")


def clean(args):
    """Delete build output"""
    shutil.rmtree(BUILD, ignore_errors=True)


def main():
    continue_in_venv()
    if hasattr(sys.stdout, "reconfigure"):
        sys.stdout.reconfigure(errors="replace")  # the board may print bytes the terminal cannot show

    parser = argparse.ArgumentParser(description="Build, flash and watch the ESP32 drawing gadget.",
                                     epilog=f"Apps: {', '.join(app_names())}")
    commands = parser.add_subparsers(dest="command", metavar="command")
    takes_app = {build, flash, run}
    takes_port = {flash, run, monitor, log, screenshot}
    for function in (setup, build, flash, monitor, run, log, screenshot, apps, ports, clean):
        command = commands.add_parser(function.__name__, help=function.__doc__, description=function.__doc__)
        command.set_defaults(function=function)
        if function in takes_app:
            command.add_argument("app", nargs="?", default=DEFAULT_APP, help=f"folder in apps/ (default: {DEFAULT_APP})")
        if function in takes_port:
            command.add_argument("--port", help="serial port of the board (default: found automatically)")
    commands.choices["log"].add_argument("--seconds", type=float, default=8, help="how long to listen (default: 8)")
    commands.choices["screenshot"].add_argument("--out", default=str(BUILD / "screenshot.png"))
    commands.choices["screenshot"].add_argument("--scale", type=int, default=3, help="enlarge each pixel (default: 3)")

    args = parser.parse_args()
    if not args.command:
        parser.print_help()
        return
    args.function(args)


if __name__ == "__main__":
    main()
