# lambda-core

Code shared by every λ device, as mu-core is for the mu family. If a second device or probe would copy something, it lives here and both use it.

| Path | What it is |
|---|---|
| `builder/modulator_build.py` | Builds a modulator document from one Nitro core: outputs, mapping arrows, the Offset knob, the `extend` hook for a device's own panel, read-order check, revision id, codec run. |
| `builder/modulator.py` | The document shell, from Polarity's `devices/common/modulator.py` (used with permission; see its header). |
| `builder/panel.py` | Panel patterns proven on Bitwig 6.1.10: `Window` (plate, live drawings, SVG text, knobs, popups, triggers, show-when expressions), `pop_out_slot` (the 17 x 17 slot with four arrows and the ↗ button), choice / settable / trigger parameters, `extra_core` (a second Nitro core). |
| `builder/step_buttons.py` | LED buttons you click to step a mode: a parameter per mode (stored as index / 8), one writer core that reads nothing, a trigger per value with only the next shown, SVG rings. Proven by Probe Read Steps (steps, main core follows, survives reload); its header explains why. Use it for every mode button. |
| `builder/layout.py` | A device's `layout.json` (Victor's): loads it and checks it. No two items share a cell, everything sits 1 unit inside the window, and text fits. The build refuses a layout that fails. |
| `builder/preview.py` | Draws a `panel.Window` offline as Bitwig places things (SVGs at their px size, shaders over their rect, expressions), to check a window before loading it. |
| `builder/assemble.py` | Nitro has no include: builds a `.nitro` from a template's `//@include` lines, and can compile it with the 6.1.10 compiler. |
| `builder/lambda_ast.py` | What each workspace's `nitro_ast.py` shim calls, so the gate can check readable source against the built core. |
| `sksl/plate.sksl` | The λ panel plate: #1E1F22 with a #8A8C92 edge. A drawing, because a window-sized SVG does not line up. |
| `sksl/mode_led.sksl` | A round LED ring lit green, amber or red for a three-way setting (input `audioLow.x` 0, 1, 2). |

## Using it

A device's `build.py`:

```python
HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parents[1] / "lambda-core" / "builder"))
import modulator_build, panel

def extend(body, main, items, pending, control, core, **_):
    window = panel.Window(body, pending, 48, 60)
    window.plate(core, 4)
    ...
    panel.pop_out_slot(body, items, pending, window.panel(main))

modulator_build.main(HERE, 4, extend=extend, extra_outputs=1)
```

Its `bitwig-project.json` lists shared shaders by relative path, e.g. `"../../lambda-core/sksl/plate.sksl"`. Its `nitro_ast.py` is the 8-line shim (copy one from any workspace).

## Rules

- A change here can change every device. Rebuild every device and probe after one, and check the gate passes. A pure refactor must leave every build's SHA-256 unchanged.
- Only proven patterns: a panel trick goes into `panel.py` after a probe has shown it working in Bitwig, with its finding in `docs/nitro-notes.md`.
- Nothing from Bitwig's own files, ever.
