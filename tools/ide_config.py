#!/usr/bin/env python3
"""Generate .vscode/c_cpp_properties.json from the last build (called by gadget.py build).

The ESP32 headers (Preferences.h, SPI.h...) live deep inside the Arduino
toolchain. This reads the exact compiler flags of the build and hands the
include paths and defines to the VS Code C/C++ extension, so autocomplete and
error squiggles match what the compiler sees.
"""
import json
import shlex
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent


def expand(args):
    """Inline @response-files, which the ESP32 core uses for its long flag lists."""
    for arg in args:
        if arg.startswith("@") and Path(arg[1:]).is_file():
            yield from expand(shlex.split(Path(arg[1:]).read_text()))
        else:
            yield arg


def parse(args):
    includes, defines, prefix = [], [], ""
    args = list(expand(args))
    i = 0
    while i < len(args):
        arg = args[i]
        nxt = args[i + 1] if i + 1 < len(args) else ""
        if arg in ("-I", "-isystem"):
            includes.append(nxt); i += 1
        elif arg == "-iprefix":
            prefix = nxt; i += 1
        elif arg in ("-iwithprefixbefore", "-iwithprefix"):
            includes.append(prefix + nxt); i += 1
        elif arg.startswith("-I"):
            includes.append(arg[2:])
        elif arg == "-D":
            defines.append(nxt); i += 1
        elif arg.startswith("-D"):
            defines.append(arg[2:])
        i += 1
    return args[0], includes, defines


def update(build_dir):
    """Rewrites .vscode/c_cpp_properties.json from the build in `build_dir`."""
    database = Path(build_dir) / "compile_commands.json"
    if not database.is_file():
        print(f"ide_config: {database} not found, skipping")
        return
    entries = json.loads(database.read_text())
    sketch = next((e for e in entries if e["file"].endswith(".ino.cpp")), None)
    if sketch is None:
        print("ide_config: no sketch entry in compile_commands.json, skipping")
        return
    args = sketch.get("arguments") or shlex.split(sketch["command"])
    compiler, includes, defines = parse(args)

    includes = list(dict.fromkeys(p for p in includes if Path(p).is_dir()))
    arduino_h = next((str(Path(p) / "Arduino.h") for p in includes if (Path(p) / "Arduino.h").is_file()), None)
    config = {
        "name": "ESP32",
        "compilerPath": compiler,
        "includePath": ["${workspaceFolder}/lib/**"] + includes,
        "defines": list(dict.fromkeys(defines)),
        "forcedInclude": [arduino_h] if arduino_h else [],
        "cStandard": "gnu17",
        "cppStandard": "gnu++23",
        "intelliSenseMode": "gcc-x86",
    }
    vscode = ROOT / ".vscode"
    vscode.mkdir(exist_ok=True)
    (vscode / "c_cpp_properties.json").write_text(
        json.dumps({"version": 4, "configurations": [config]}, indent=2) + "\n")

    settings_path = vscode / "settings.json"
    if not settings_path.exists():
        settings_path.write_text(json.dumps({
            "files.associations": {"*.ino": "cpp"},
        }, indent=2) + "\n")
    print(f"ide_config: editor config updated ({len(includes)} include paths)")


if __name__ == "__main__":
    update(sys.argv[1])
