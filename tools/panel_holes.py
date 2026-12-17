#!/usr/bin/env python3
"""List the holes and slider slots of an upstream panel drawing, in millimetres.

    python tools/panel_holes.py third_party/eurorack/plaits/hardware_design/panel/plaits_v50.ai

The upstream .ai files are PDF-compatible. Holes are the red-stroked circles and
slots the red-stroked rectangles. Positions are from the panel's top-left corner, the
numbers used in each product's <module>_panel.cc. Needs only the Python standard library.
"""
import re
import sys
import zlib

MM = 25.4 / 72.0


def streams(data):
    out = []
    for m in re.finditer(rb"stream\r?\n", data):
        end = data.find(b"endstream", m.end())
        try:
            out.append(zlib.decompress(data[m.end():end]).decode("latin1"))
        except Exception:
            pass
    return out


def mul(a, b):
    return (a[0] * b[0] + a[1] * b[2], a[0] * b[1] + a[1] * b[3], a[2] * b[0] + a[3] * b[2],
            a[2] * b[1] + a[3] * b[3], a[4] * b[0] + a[5] * b[2] + b[4], a[4] * b[1] + a[5] * b[3] + b[5])


def apply(m, x, y):
    return (m[0] * x + m[2] * y + m[4], m[1] * x + m[3] * y + m[5])


def is_red(stroke):
    # CMYK red from the drawings: no cyan, strong magenta and yellow.
    return bool(stroke) and stroke[0] == "K" and stroke[1][0] < 0.1 and stroke[1][1] > 0.9 and stroke[1][2] > 0.85


def main(path):
    data = open(path, "rb").read()
    box = re.search(rb"/MediaBox\s*\[([^\]]*)\]", data)
    width, height = [float(v) for v in box.group(1).split()[2:4]]
    tokens = re.findall(r"\[[^\]]*\]|\(.*?\)|/\S+|[^\s]+", "\n".join(streams(data)))
    ctm, stack, args, path_ops, stroke = (1, 0, 0, 1, 0, 0), [], [], [], None
    holes, slots = set(), set()
    for t in tokens:
        if re.match(r"^-?[\d.]+$", t) or t[0] in "/[(":
            args.append(t)
            continue
        n = [float(a) for a in args if re.match(r"^-?[\d.]+$", a)]
        if t == "q":
            stack.append((ctm, stroke))
        elif t == "Q" and stack:
            ctm, stroke = stack.pop()
        elif t == "cm" and len(n) == 6:
            ctm = mul(tuple(n), ctm)
        elif t in ("m", "l") and len(n) >= 2:
            path_ops.append((t, apply(ctm, n[0], n[1])))
        elif t == "c" and len(n) == 6:
            path_ops.append(("c", apply(ctm, n[4], n[5])))
        elif t == "re" and len(n) == 4:
            path_ops.append(("re", [apply(ctm, n[0], n[1]), apply(ctm, n[0] + n[2], n[1] + n[3])]))
        elif t == "K":
            stroke = ("K", tuple(n))
        elif t in ("S", "s", "B", "b") and is_red(stroke):
            for k, p in path_ops:
                if k == "re":
                    (x0, y0), (x1, y1) = p
                    slots.add((round(min(x0, x1) * MM, 2), round((height - max(y0, y1)) * MM, 2),
                               round(abs(x1 - x0) * MM, 2), round(abs(y1 - y0) * MM, 2)))
            pts = [p for k, p in path_ops if k in ("m", "l", "c")]
            if sum(1 for k, _ in path_ops if k == "c") >= 4 and len(pts) >= 5:
                xs, ys = [p[0] for p in pts], [p[1] for p in pts]
                w, h = max(xs) - min(xs), max(ys) - min(ys)
                if abs(w - h) < 0.6:
                    holes.add((round((max(xs) + min(xs)) / 2 * MM, 2),
                               round((height - (max(ys) + min(ys)) / 2) * MM, 2), round(w * MM, 2)))
        if t in ("S", "s", "f", "F", "f*", "B", "b", "B*", "b*", "n"):
            path_ops = []
        args = []
    print(f"panel {width * MM:.1f} x {height * MM:.1f} mm; x, y from the top-left; diameter in mm")
    print("holes (x, y, diameter):")
    for x, y, d in sorted(holes, key=lambda h: (round(h[1]), h[0])):
        print(f"  {x:7.2f} {y:7.2f}  {d:5.2f}")
    print("slots (x, y, width, height), the panel outline included if drawn:")
    for s in sorted(slots):
        print("  %7.2f %7.2f  %5.2f %5.2f" % s)


if __name__ == "__main__":
    if len(sys.argv) != 2:
        sys.exit(__doc__)
    main(sys.argv[1])
