#!/usr/bin/env python3
"""Ask the running app for a screenshot and save it as a PNG.

The app must answer the serial command `s` with:
    SHOT <width> <height>
    <one line of 4-digit hex RGB565 pixels per row>
    END
Standard library only (macOS / Linux).
"""
import argparse
import os
import struct
import sys
import time
import zlib

from serial_log import open_port


def read_lines(fd, timeout):
    """Yield text lines from the port until `timeout` seconds pass without a full shot."""
    buffer = b""
    deadline = time.monotonic() + timeout
    while time.monotonic() < deadline:
        try:
            chunk = os.read(fd, 65536)
        except BlockingIOError:
            chunk = b""
        if not chunk:
            time.sleep(0.01)
            continue
        buffer += chunk
        while b"\n" in buffer:
            line, buffer = buffer.split(b"\n", 1)
            yield line.decode("ascii", "replace").strip()


def capture(fd, timeout):
    width = height = None
    rows = []
    os.write(fd, b"s")
    last_request = time.monotonic()
    for line in read_lines(fd, timeout):
        if line.startswith("SHOT "):
            _, w, h = line.split()
            width, height, rows = int(w), int(h), []
        elif line == "END" and width:
            if len(rows) == height:
                return width, height, rows
            width = None  # corrupted transfer: ask again
        elif width and len(line) == width * 4:
            rows.append(line)
        if width is None and time.monotonic() - last_request > 2:
            os.write(fd, b"s")  # board may have been restarting; ask again
            last_request = time.monotonic()
    raise SystemExit("screenshot: no answer from the board (does this app support it?)")


def rgb565_to_rgb(value):
    r, g, b = (value >> 11) & 0x1F, (value >> 5) & 0x3F, value & 0x1F
    return bytes(((r * 255 + 15) // 31, (g * 255 + 31) // 63, (b * 255 + 15) // 31))


def write_png(path, width, height, rows, scale):
    raw = bytearray()
    for row in rows:
        pixels = [rgb565_to_rgb(int(row[i:i + 4], 16)) for i in range(0, width * 4, 4)]
        line = b"\x00" + b"".join(p * scale for p in pixels)
        raw += line * scale

    def chunk(kind, data):
        body = kind + data
        return struct.pack(">I", len(data)) + body + struct.pack(">I", zlib.crc32(body))

    header = struct.pack(">IIBBBBB", width * scale, height * scale, 8, 2, 0, 0, 0)
    with open(path, "wb") as png:
        png.write(b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", header)
                  + chunk(b"IDAT", zlib.compress(bytes(raw))) + chunk(b"IEND", b""))


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("port")
    parser.add_argument("--baud", type=int, default=115200)
    parser.add_argument("--out", default="build/screenshot.png")
    parser.add_argument("--scale", type=int, default=3, help="enlarge each pixel")
    parser.add_argument("--timeout", type=float, default=60)
    args = parser.parse_args()

    fd = open_port(args.port, args.baud)
    try:
        width, height, rows = capture(fd, args.timeout)
    finally:
        os.close(fd)
    os.makedirs(os.path.dirname(args.out) or ".", exist_ok=True)
    write_png(args.out, width, height, rows, args.scale)
    print(f"screenshot: saved {args.out} ({width}x{height}, enlarged x{args.scale})")
    return 0


if __name__ == "__main__":
    sys.exit(main())
