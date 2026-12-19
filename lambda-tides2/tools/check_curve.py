#!/usr/bin/env python3
"""Checks the display shader's curve formulas (device/curve.sksl) against the device's own tables
(nitro/tables.nitrofrag): the Shape rows 5 to 11 of the wave table and both fold tables. The
functions below are line-for-line copies of the shader's. Prints the largest difference of each;
the display passes when all are under 0.01 (1 % of full scale, under a pixel)."""
import math
import re
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
TABLES = (HERE.parent / "nitro" / "tables.nitrofrag").read_text(encoding="utf-8")
EXPO_MAX, BIPOLAR_MAX, UNIPOLAR_MAX = 0.99319593, 1.24985048, 1.32693778


def table(name):
    body = re.search(name + r"\s*=\s*\[(.*?)\]", TABLES, re.S).group(1)
    return [float(v) for v in body.replace("\n", " ").split(",")]


def rising(row, t):
    if row <= 6:
        return math.log(max(1.0 - t * EXPO_MAX, 1e-6)) / -5.0
    if row == 7:
        return math.acos(min(max(1.0 - 2.0 * t, -1.0), 1.0)) / math.pi
    if row == 8:
        return t
    if row == 9:
        return 0.5 - 0.5 * math.cos(math.pi * t)
    return (1.0 - math.exp(-5.0 * t)) / EXPO_MAX


def row_value(row, u):
    if u <= 0.5:
        return rising(row, min(2.0 * u, 1.0))
    if row in (6, 10):
        return rising(row, 2.0 - 2.0 * u)
    return 1.0 - rising(row, max(2.0 * u - 1.0 - 1.0 / 512.0, 0.0))


def bipolar_fold(index):
    x = 2.0 * index - 1.0
    w = math.exp(-x * x * 4.0) ** 2
    return (math.sin(8.0 * math.pi * x) * w + math.atan(3.0 * x) * (1.0 - w)) / BIPOLAR_MAX


def unipolar_fold(x):
    w = math.exp(-x * x * 4.0) ** 2
    return ((0.38 * math.sin(16.0 * math.pi * x) + 4.0 * x) * w + math.atan(4.0 * x) * (1.0 - w)) / UNIPOLAR_MAX


if __name__ == "__main__":
    wavetable = table(r"lut_wavetable")
    bipolar, unipolar = table(r"lut_bipolar_fold"), table(r"lut_unipolar_fold")
    worst = 0.0
    for row in range(5, 12):
        # The device reads entry floor(1024 u) (and u = 1 reads entry 0): compare at the entries.
        err = max(abs(row_value(row, k / 1024.0) - wavetable[row * 1025 + k] / 32768.0) for k in range(1024))
        print(f"shape row {row}: largest difference {err:.5f}")
        worst = max(worst, err)
    err = max(abs(bipolar_fold(k / 1024.0) - bipolar[k]) for k in range(1025))
    print(f"bipolar fold: largest difference {err:.5f}")
    worst = max(worst, err)
    err = max(abs(unipolar_fold(k / 1024.0) - unipolar[k]) for k in range(1025))
    print(f"unipolar fold: largest difference {err:.5f}")
    worst = max(worst, err)
    print("PASS" if worst < 0.01 else "FAIL")
    sys.exit(0 if worst < 0.01 else 1)
