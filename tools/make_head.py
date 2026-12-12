#!/usr/bin/env python3
"""Cut a face out of a photo and turn it into a small picture for the board.

    python3 tools/make_head.py photo.png --polygon "95,130 100,95 ..." \
        --height 56 --out apps/tower/BobHead.h

The polygon is the outline of the head, in pixels of the photo. Everything
outside it becomes transparent, and a white border is added around the cut-out
like a sticker. A preview is saved next to the header (build/head_preview.png).

Only the Python standard library is used. The photo must be a plain 8-bit PNG
(on a Mac: `sips -s format png photo.jpg --out photo.png`).
"""
import argparse
import struct
import zlib
from pathlib import Path

TRANSPARENT = 0xF81F  # colour key: this exact RGB565 value means "see through"
BORDER = (255, 255, 255)


def read_png(path):
    """Returns (width, height, rows) with rows[y][x] = (r, g, b)."""
    data = Path(path).read_bytes()
    if data[:8] != b"\x89PNG\r\n\x1a\n":
        raise SystemExit(f"{path} is not a PNG file")
    position, compressed = 8, b""
    while position < len(data):
        length, kind = struct.unpack(">I4s", data[position:position + 8])
        body = data[position + 8:position + 8 + length]
        if kind == b"IHDR":
            width, height, depth, color_type, _, _, interlace = struct.unpack(">IIBBBBB", body)
        elif kind == b"IDAT":
            compressed += body
        position += 12 + length
    channels = {2: 3, 6: 4, 0: 1, 4: 2}.get(color_type)
    if depth != 8 or channels is None or interlace:
        raise SystemExit("Unsupported PNG (need 8-bit, not interlaced, no palette)")

    raw = zlib.decompress(compressed)
    stride = width * channels
    rows, previous = [], bytearray(stride)
    for y in range(height):
        start = y * (stride + 1)
        filter_type = raw[start]
        line = bytearray(raw[start + 1:start + 1 + stride])
        for i in range(stride):
            left = line[i - channels] if i >= channels else 0
            up = previous[i]
            up_left = previous[i - channels] if i >= channels else 0
            if filter_type == 1:
                line[i] = (line[i] + left) & 255
            elif filter_type == 2:
                line[i] = (line[i] + up) & 255
            elif filter_type == 3:
                line[i] = (line[i] + (left + up) // 2) & 255
            elif filter_type == 4:
                estimate = left + up - up_left
                distances = (abs(estimate - left), abs(estimate - up), abs(estimate - up_left))
                nearest = (left, up, up_left)[distances.index(min(distances))]
                line[i] = (line[i] + nearest) & 255
        if channels >= 3:
            rows.append([tuple(line[x * channels:x * channels + 3]) for x in range(width)])
        else:
            rows.append([(line[x * channels],) * 3 for x in range(width)])
        previous = line
    return width, height, rows


def write_png(path, width, height, pixels):
    """pixels[y][x] = (r, g, b)."""
    def chunk(kind, body):
        return struct.pack(">I", len(body)) + kind + body + struct.pack(">I", zlib.crc32(kind + body))

    raw = b"".join(b"\x00" + bytes(c for pixel in row for c in pixel) for row in pixels)
    Path(path).parent.mkdir(parents=True, exist_ok=True)
    Path(path).write_bytes(
        b"\x89PNG\r\n\x1a\n"
        + chunk(b"IHDR", struct.pack(">IIBBBBB", width, height, 8, 2, 0, 0, 0))
        + chunk(b"IDAT", zlib.compress(raw))
        + chunk(b"IEND", b""))


def inside(polygon, x, y):
    result = False
    for (x1, y1), (x2, y2) in zip(polygon, polygon[1:] + polygon[:1]):
        if (y1 > y) != (y2 > y) and x < x1 + (y - y1) * (x2 - x1) / (y2 - y1):
            result = not result
    return result


def to_rgb565(r, g, b):
    return ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3)


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("photo")
    parser.add_argument("--polygon", required=True, help='head outline: "x,y x,y x,y ..."')
    parser.add_argument("--height", type=int, default=56, help="height of the face on the board, px")
    parser.add_argument("--brightness", type=float, default=1.0, help="1.0 = unchanged")
    parser.add_argument("--name", default="BOB_HEAD")
    parser.add_argument("--out", required=True, help="C++ header to write")
    parser.add_argument("--preview", default="build/head_preview.png")
    args = parser.parse_args()

    polygon = [tuple(float(v) for v in pair.split(",")) for pair in args.polygon.split()]
    _, _, photo = read_png(args.photo)

    left, right = min(p[0] for p in polygon), max(p[0] for p in polygon)
    top, bottom = min(p[1] for p in polygon), max(p[1] for p in polygon)
    scale = (bottom - top) / args.height          # photo pixels per board pixel
    face_width = round((right - left) / scale)
    width, height = face_width + 2, args.height + 2  # 1 px margin for the border

    # Shrink: each board pixel is the average of the photo pixels it covers.
    image = [[None] * width for _ in range(height)]
    for oy in range(args.height):
        for ox in range(face_width):
            total, covered, samples = [0, 0, 0], 0, 0
            y = top + oy * scale
            while y < top + (oy + 1) * scale:
                x = left + ox * scale
                while x < left + (ox + 1) * scale:
                    samples += 1
                    if inside(polygon, x, y):
                        covered += 1
                        pixel = photo[min(int(y), len(photo) - 1)][min(int(x), len(photo[0]) - 1)]
                        for c in range(3):
                            total[c] += pixel[c]
                    x += 1
                y += 1
            if covered * 2 >= samples:
                image[oy + 1][ox + 1] = tuple(
                    min(255, round(total[c] / covered * args.brightness)) for c in range(3))

    # Sticker border: empty pixels touching the face turn white.
    face = [[pixel is not None for pixel in row] for row in image]
    for y in range(height):
        for x in range(width):
            if face[y][x]:
                continue
            for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)):
                nx, ny = x + dx, y + dy
                if 0 <= nx < width and 0 <= ny < height and face[ny][nx]:
                    image[y][x] = BORDER
                    break

    values = []
    for row in image:
        for pixel in row:
            value = TRANSPARENT if pixel is None else to_rgb565(*pixel)
            if pixel is not None and value == TRANSPARENT:
                value ^= 0x0020  # nudge a real pixel off the colour key
            values.append(value)

    lines = [
        "// Generated by tools/make_head.py. Do not edit by hand: run the tool again.",
        "#pragma once",
        "",
        "#include <Arduino.h>",
        "",
        f"constexpr int16_t {args.name}_WIDTH = {width};",
        f"constexpr int16_t {args.name}_HEIGHT = {height};",
        f"constexpr uint16_t {args.name}_TRANSPARENT = 0x{TRANSPARENT:04X};",
        "",
        f"const uint16_t {args.name}_PIXELS[] PROGMEM = {{",
    ]
    for y in range(height):
        row = values[y * width:(y + 1) * width]
        lines.append("  " + ",".join(f"0x{v:04X}" for v in row) + ",")
    lines.append("};")
    Path(args.out).parent.mkdir(parents=True, exist_ok=True)
    Path(args.out).write_text("\n".join(lines) + "\n")

    # Preview, enlarged, on a dark background.
    zoom, background = 6, (20, 40, 70)
    preview = [[(image[y // zoom][x // zoom] or background) for x in range(width * zoom)]
               for y in range(height * zoom)]
    write_png(args.preview, width * zoom, height * zoom, preview)
    print(f"{args.out}: {width}x{height} px, preview in {args.preview}")


if __name__ == "__main__":
    main()
