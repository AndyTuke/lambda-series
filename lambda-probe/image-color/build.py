#!/usr/bin/env python3
"""Builds Probe Image Color: Probe Image plus the guessed image fields (see ../image/build.py).

Strip and A: color#6521 = 0 (Byte). B: color#6521 = 6, and its circle uses currentColor.
C: opacity#6768 = 0.5 (Double). D: scale#6767 = 2.0 (Double).
"""
import importlib.util
from pathlib import Path

HERE = Path(__file__).resolve().parent
spec = importlib.util.spec_from_file_location("probe_image_build", HERE.parent / "image" / "build.py")
image = importlib.util.module_from_spec(spec)
spec.loader.exec_module(image)

if __name__ == "__main__":
    image.modulator_build.main(HERE, 1, extend=image.make_extend(True))
