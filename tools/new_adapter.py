#!/usr/bin/env python3
"""Create a new product folder from tools/adapter_template.

    python tools/new_adapter.py <upstream-folder> "<Working Title>"

Writes lambda-<upstream-folder>/ (module code, smoke test, plugin entry and CMake file),
removes the matching planned/<upstream-folder>/ placeholder and prints the one CMake line to add. The result builds and passes its smoke test as
a silent placeholder.
"""
import re
import sys
from pathlib import Path

root = Path(__file__).resolve().parent.parent
tpl = root / "tools" / "adapter_template"

if len(sys.argv) != 3:
    sys.exit(__doc__)
upstream, title = sys.argv[1], sys.argv[2]
name = re.sub(r"[^a-z0-9_]", "", upstream.lower())
cls = "".join(p.capitalize() for p in re.split(r"[_\-]+", name)) + "Module"
ident = re.sub(r"[^a-z0-9]+", "_", title.lower()).strip("_")
if not (root / "third_party" / "eurorack" / upstream).is_dir():
    sys.exit(f"third_party/eurorack/{upstream} not found (is the submodule initialised?)")

dest = root / f"lambda-{upstream}"
if (dest / f"{name}_module.cc").exists():
    sys.exit(f"lambda-{upstream} already has an adapter")

tokens = {"@UPSTREAM@": upstream, "@NAME@": name, "@CLASS@": cls, "@TITLE@": title, "@ID@": ident}

def fill(text):
    for k, v in tokens.items():
        text = text.replace(k, v)
    return text

files = {
    "module.h.in": f"{name}_module.h",
    "module.cc.in": f"{name}_module.cc",
    "CMakeLists.txt.in": "CMakeLists.txt",
    "test/smoke_test.cc.in": "test/smoke_test.cc",
}
(dest / "test").mkdir(parents=True, exist_ok=True)
for src, out in files.items():
    (dest / out).write_text(fill((tpl / src).read_text(encoding="utf-8")), encoding="utf-8")
(dest / "placeholder.cc").write_text("// Replace with the upstream DSP sources in CMakeLists.txt.\n", encoding="utf-8")
(dest / "README.md").write_text(
    f"# lambda-{upstream}\n\nProduct folder for `third_party/eurorack/{upstream}`: **{title}** (working title). "
    f"Generated from the template; the DSP is not wired in yet. See [docs/modules.md](../docs/modules.md).\n",
    encoding="utf-8")
(dest / "plugin.cc").write_text(fill((tpl / "plugin.cc.in").read_text(encoding="utf-8")), encoding="utf-8")

planned = root / "planned" / upstream
if planned.is_dir():
    for f in planned.iterdir():
        f.unlink()
    planned.rmdir()

print(f"Created lambda-{upstream}/ ({cls}). Now add to the top-level CMakeLists.txt, with the other products:\n")
print(f"    add_subdirectory(lambda-{upstream})\n")
print("Then pick a unique 4-character PLUGIN_CODE in lambda-%s/CMakeLists.txt (it is marked)." % upstream)
