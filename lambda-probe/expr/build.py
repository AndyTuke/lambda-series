#!/usr/bin/env python3
"""Probes Expr 1 to 6: which panel show-when tests Bitwig understands. Each is a knob on VAL
(0 to 100 %) and one LED ring shown while the probe's test holds; the text says over which part
of the knob's travel it should light. "VAL == x" is the only form proven so far. If maths works
(and, or, *, floor, %), an LED can read one digit of a packed setting with one picture per colour
instead of one per combination (lambda-core/builder/led_buttons.py). One test per device, since
a test Bitwig cannot read might stop the device loading. Build: python build.py <1..6>."""
from pathlib import Path
import json
import sys
import uuid

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parents[1] / "lambda-core" / "builder"))
import modulator_build  # noqa: E402
import panel  # noqa: E402

# The test, and where on the knob it should light.
EXPRS = {
    1: ("VAL > 0.5", "lit above 50%"),
    2: ("VAL > 0.25 && VAL < 0.75", "lit from 25% to 75%"),
    3: ("VAL < 0.25 || VAL > 0.75", "lit below 25% and above 75%"),
    4: ("VAL * 4 > 2", "lit above 50%"),
    5: ("floor(VAL * 4) == 1", "lit from 25% to 50%"),
    6: ("(VAL * 8) % 2 >= 1", "lit 12-25%, 37-50%, 62-75%, 87-100%"),
    7: ("(VAL > 0.1 && VAL < 0.3) || (VAL > 0.6 && VAL < 0.8)", "lit 10-30% and 60-80%"),
    8: ("VAL > 0.1 && VAL < 0.3 || VAL > 0.6 && VAL < 0.8", "lit 10-30% and 60-80%"),
    9: ("((VAL * 16) & 4) == 4", "lit 25-50% and 75-100%"),
}
GREEN = "#00F099"


def make_extend(n: int):
    test, expect = EXPRS[n]

    def extend(body, main, items, pending, control, core, **_):
        children = body["fields"]["child_components#173"]["value"]
        val = panel.settable(control, "VAL", "Value", 0.0, 1.0)
        val["fields"]["value_type#702"]["value"]["fields"]["unit#296"] = modulator_build.v("Byte", 1)
        children.append({"Object": val})
        window = panel.Window(body, pending, 40, 24)
        window.plate(core, 1)
        window.text((1, 1, 38, 3), test, size_px=8)
        window.text((1, 4, 38, 3), expect, panel.DIM, 7)
        window.knob(val, (7, 9, 10, 9))
        window.led(val, (25, 10, 7, 7), {})          # the dark ring
        vb = 'viewBox="0 0 28 28"'
        ring = window.image(f'<svg {panel.NS} {vb}><circle cx="14" cy="14" r="8" fill="#26272b" stroke="{GREEN}" '
                            f'stroke-width="2.5"/><circle cx="14" cy="14" r="3" fill="{GREEN}" fill-opacity="0.5"/></svg>',
                            (25, 10, 7, 7))
        window.shown_when(ring, test, False)
        panel.pop_out_slot(body, items, pending, window.panel(main))
    return extend


def workspace(n: int) -> Path:
    """Probe Expr n's own folder (manifest, core, gate shim), made on first build."""
    folder = HERE.parent / f"expr-{n}"
    folder.mkdir(exist_ok=True)
    manifest = folder / "bitwig-project.json"
    if not manifest.exists():
        manifest.write_text(json.dumps({
            "schemaVersion": 1, "projectId": f"lambda.probe-expr-{n}", "name": f"Probe Expr {n}",
            "surface": "modulator", "target": {"bitwigVersion": "6.1.10", "platform": "windows-x86_64"},
            "identity": {"uuid": str(uuid.uuid4()), "creator": "lambda-series", "category": "Math"},
            "presentation": {"type": "modulator", "description": f"Probe: does the panel test '{EXPRS[n][0]}' work?"},
            "sources": {"nitro": ["probe.nitro"], "sksl": ["../../lambda-core/sksl/plate.sksl"]},
            "adapter": {"type": "external-builder", "argv": ["python", "{workspace}/build.py", "--output", "{output}"]},
            "output": {"path": f"build/windows-6.1.10/Probe Expr {n}.bwmodulator",
                       "libraryPath": f"My Modulators/Probe Expr {n}.bwmodulator"},
            "preflight": {"profile": "source-document"}}, indent=2) + "\n", encoding="utf-8", newline="\n")
        (folder / "probe.nitro").write_text((HERE / "probe.nitro").read_text(encoding="utf-8"), encoding="utf-8", newline="\n")
        (folder / "nitro_ast.py").write_text((HERE / "nitro_ast.py").read_text(encoding="utf-8"), encoding="utf-8", newline="\n")
        (folder / "build.py").write_text(f'''#!/usr/bin/env python3
"""Builds Probe Expr {n} (see ../expr/build.py)."""
import importlib.util
from pathlib import Path

HERE = Path(__file__).resolve().parent
spec = importlib.util.spec_from_file_location("probe_expr_build", HERE.parent / "expr" / "build.py")
expr = importlib.util.module_from_spec(spec)
spec.loader.exec_module(expr)

if __name__ == "__main__":
    expr.modulator_build.main(HERE, 1, extend=expr.make_extend({n}), extra_outputs=1)
''', encoding="utf-8", newline="\n")
    return folder


if __name__ == "__main__":
    for n in EXPRS:
        print(workspace(n))
