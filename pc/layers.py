#!/usr/bin/env python3
"""Check that each part of src/ only uses the parts it's allowed to.   python3 pc/layers.py

The cellular automata don't know there's a display, and the display doesn't know what it's showing.
"""
import pathlib
import re
import sys

MAY_USE = {
    "life": set(),
    "clock": {"life"},
    "shows": {"life", "clock"},
    "display": {"life"},                 # only for the list of cells and the size of the board
    "web": {"life", "shows", "options"},
}
# The test picture is a show about the display, so it uses both.
EXCEPTIONS = {("display/panel_test.h", "shows")}

src = pathlib.Path(__file__).resolve().parent.parent / "src"
wrong = 0
for path in sorted(src.rglob("*.h")):
    name = path.relative_to(src)
    part = name.parts[0]
    if part not in MAY_USE:
        continue                         # settings.h and options.h, at the top
    for include in re.findall(r'^\s*#include "([^"]+)"', path.read_text(), re.M):
        target = (path.parent / include).resolve().relative_to(src).parts[0].removesuffix(".h")
        if target != part and target not in MAY_USE[part] and (name.as_posix(), target) not in EXCEPTIONS:
            print(f"{name} uses {include}, but {part}/ may only use: {', '.join(sorted(MAY_USE[part])) or 'itself'}")
            wrong += 1
print("Something is wrong." if wrong else "Every part keeps to itself.")
sys.exit(wrong > 0)
