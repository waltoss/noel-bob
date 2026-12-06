#!/usr/bin/env python3
"""Restart the ESP32 and print its serial output for a fixed time.

Unlike an interactive monitor this exits on its own, so it suits scripts and
AI agents. Standard library only (macOS / Linux).
"""
import argparse
import fcntl
import os
import struct
import sys
import termios
import time


def open_port(path: str, baud: int) -> int:
    fd = os.open(path, os.O_RDWR | os.O_NOCTTY | os.O_NONBLOCK)
    attrs = termios.tcgetattr(fd)
    attrs[0] = attrs[1] = attrs[3] = 0  # raw: no input/output/local processing
    attrs[2] = termios.CS8 | termios.CREAD | termios.CLOCAL
    attrs[4] = attrs[5] = getattr(termios, f"B{baud}")
    termios.tcsetattr(fd, termios.TCSANOW, attrs)
    return fd


def set_line(fd: int, line: int, on: bool) -> None:
    request = termios.TIOCMBIS if on else termios.TIOCMBIC
    fcntl.ioctl(fd, request, struct.pack("I", line))


def reset_board(fd: int) -> None:
    """Pulse the EN pin (wired to RTS) while keeping the boot pin (DTR) idle."""
    set_line(fd, termios.TIOCM_DTR, False)
    set_line(fd, termios.TIOCM_RTS, True)
    time.sleep(0.2)
    set_line(fd, termios.TIOCM_RTS, False)


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("port")
    parser.add_argument("--baud", type=int, default=115200)
    parser.add_argument("--seconds", type=float, default=8)
    parser.add_argument("--no-reset", action="store_true", help="listen without restarting the board")
    args = parser.parse_args()

    fd = open_port(args.port, args.baud)
    try:
        if not args.no_reset:
            reset_board(fd)
        deadline = time.monotonic() + args.seconds
        while time.monotonic() < deadline:
            try:
                chunk = os.read(fd, 4096)
            except BlockingIOError:
                chunk = b""
            if chunk:
                sys.stdout.write(chunk.decode("utf-8", "replace"))
                sys.stdout.flush()
            else:
                time.sleep(0.02)
    finally:
        os.close(fd)
    return 0


if __name__ == "__main__":
    sys.exit(main())
