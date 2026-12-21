"""Panel layout files (a device's layout.json, written by Victor) and their checks.

A layout is {"window": [w, h], "items": [{"id", "kind", "rect": [x, y, w, h], ...}, ...]} in grid
units, items in drawing order (bottom first). The plate under everything is not an item.

The rules (Andy, 2026-12-19: "make sure they don't overlap at all"):
- every rect lies inside the window, 1 unit clear of its edge, with whole-unit position and size;
- no two items share any cell (touching edges is fine);
- text fits its rect: SVG text is drawn at its own pixel size, PX px per grid unit, and a
  character of sans-serif text is taken as 0.6 x its font size wide (a safe upper bound for
  capitals and digits), its line as 1.25 x its font size tall;
- Bitwig's own text (steppers, popups, name fields) fits at BITWIG_UNITS_PER_CHAR per character
  plus the control's own arrows.
"""
from __future__ import annotations

import json
from pathlib import Path

PX = 4                      # SVG px per grid unit (measured: Probe SVG Size)
CHAR_EM = 0.6               # sans-serif character width / font size, upper bound
LINE_EM = 1.25
BITWIG_UNITS_PER_CHAR = 2   # Bitwig's control text, conservative
ARROWS = {"stepper": 4, "popup": 3, "name": 0}   # a stepper: ◀ and ▶, about 2 units each

# A knob's drawn size in grid units (ring included) for knob_size 0 to 3, measured from Andy's
# screenshot of Probe Big Window (2026-12-21, about +-1 unit). It does not grow with its rect.
KNOB_UNITS = {0: 8, 1: 6, 2: 10, 3: 15}

KINDS = {"knob", "stepper", "popup", "led", "symbol", "text", "display", "lights", "readout", "name"}


def load(path: Path) -> dict:
    return json.loads(path.read_text(encoding="utf-8"))


def text_fits(item: dict) -> str | None:
    x, y, w, h = item["rect"]
    size = item["size_px"]
    need_w = len(item["text"]) * size * CHAR_EM
    need_h = size * LINE_EM
    if need_w > w * PX or need_h > h * PX:
        return f"needs {need_w / PX:.1f} x {need_h / PX:.1f} units, has {w} x {h}"
    return None


def check(layout: dict, longest: dict[str, str] | None = None) -> list[str]:
    """Problems, empty when the layout is good. `longest`: per Bitwig-drawn item id, the longest
    text it shows (entry names, default names)."""
    problems = []
    W, H = layout["window"]
    items = layout["items"]
    ids = [item["id"] for item in items]
    for i in sorted({i for i in ids if ids.count(i) > 1}):
        problems.append(f"{i}: id used twice")
    for item in items:
        name, rect = item["id"], item["rect"]
        if item["kind"] not in KINDS:
            problems.append(f"{name}: unknown kind {item['kind']!r}")
        if len(rect) != 4 or any(int(v) != v for v in rect) or rect[2] <= 0 or rect[3] <= 0:
            problems.append(f"{name}: rect {rect} must be four whole numbers, size above 0")
            continue
        x, y, w, h = rect
        if x < 0 or y < 0 or x + w > W or y + h > H:
            problems.append(f"{name}: {rect} is outside the {W} x {H} window")
        elif x == 0 or y == 0 or x + w == W or y + h == H:
            problems.append(f"{name}: {rect} touches the window edge (keep a 1-unit margin)")
        if item["kind"] == "knob":
            need = KNOB_UNITS[item.get("knob_size", 1)]
            if w < need or h < need:
                problems.append(f"{name}: knob size {item.get('knob_size', 1)} draws {need} x {need} units, rect is {w} x {h}")
        if item["kind"] == "text":
            issue = text_fits(item)
            if issue:
                problems.append(f"{name}: text {item['text']!r} at {item['size_px']} px {issue}")
        if longest and name in longest:
            need = len(longest[name]) * BITWIG_UNITS_PER_CHAR + ARROWS.get(item["kind"], 0)
            if need > w:
                problems.append(f"{name}: {longest[name]!r} needs {need} units wide, has {w}")
    for a in range(len(items)):
        for b in range(a + 1, len(items)):
            ax, ay, aw, ah = items[a]["rect"]
            bx, by, bw, bh = items[b]["rect"]
            if ax < bx + bw and bx < ax + aw and ay < by + bh and by < ay + ah:
                problems.append(f"{items[a]['id']} {items[a]['rect']} overlaps {items[b]['id']} {items[b]['rect']}")
    return problems


def picture(layout: dict) -> str:
    """A character map of the window: each item's cells marked with one letter (key below)."""
    W, H = layout["window"]
    grid = [["." for _ in range(W)] for _ in range(H)]
    marks = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789"
    key = []
    for n, item in enumerate(layout["items"]):
        mark = marks[n % len(marks)]
        key.append(f"{mark} {item['id']}")
        x, y, w, h = item["rect"]
        for row in range(max(0, y), min(H, y + h)):
            for col in range(max(0, x), min(W, x + w)):
                grid[row][col] = "#" if grid[row][col] != "." else mark
    header = "    " + "".join(str(c // 10) if c % 10 == 0 else " " for c in range(W))
    header2 = "    " + "".join(str(c % 10) for c in range(W))
    rows = [f"{r:3d} " + "".join(line) for r, line in enumerate(grid)]
    return "\n".join([header, header2, *rows, "", "# = overlap", *key])
