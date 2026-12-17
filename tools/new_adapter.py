#!/usr/bin/env python3
"""Create a new module adapter from adapters/_template.

    python tools/new_adapter.py <upstream-folder> "<Working Title>"

Writes adapters/<upstream-folder>/ (replacing its placeholder README) and
prints the CMake lines to add. The result builds and passes its smoke test as
a silent placeholder.
"""
import re
import sys
from pathlib import Path

root = Path(__file__).resolve().parent.parent
tpl = root / "adapters" / "_template"

if len(sys.argv) != 3:
    sys.exit(__doc__)
upstream, title = sys.argv[1], sys.argv[2]
name = re.sub(r"[^a-z0-9_]", "", upstream.lower())
cls = "".join(p.capitalize() for p in re.split(r"[_\-]+", name)) + "Module"
ident = re.sub(r"[^a-z0-9]+", "_", title.lower()).strip("_")
if not (root / "third_party" / "eurorack" / upstream).is_dir():
    sys.exit(f"third_party/eurorack/{upstream} not found (is the submodule initialised?)")

dest = root / "adapters" / upstream
if (dest / f"{name}_module.cc").exists():
    sys.exit(f"adapters/{upstream} already has an adapter")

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
    f"# {upstream}\n\nAdapter for `third_party/eurorack/{upstream}`: **{title}** (working title). "
    f"Generated from the template; the DSP is not wired in yet. See [docs/modules.md](../../docs/modules.md).\n",
    encoding="utf-8")

print(f"Created adapters/{upstream}/ ({cls}). Now add:\n")
print(f"  top-level CMakeLists.txt, next to the other adapters:\n    add_subdirectory(adapters/{upstream})\n")
print("  plugin/CMakeLists.txt:")
print(f"""    lambda_add_module_plugin(lambda_{name}
      PRODUCT_NAME "{title}"
      BUNDLE_ID com.transwarp.lambda.{ident.replace('_', '')}
      MANUFACTURER_CODE Twdp PLUGIN_CODE L??1      # pick a unique 4-character code
      CLAP_ID "com.transwarp.lambda.{ident.replace('_', '-')}"
      CLAP_FEATURES instrument
      SOURCE src/{cls.replace('Module', '')}Plugin.cc
      ADAPTER lambda_{name})
""")
print(f"  plugin/src/{cls.replace('Module', '')}Plugin.cc:")
print(f"""    #include <memory>
    #include "../../adapters/{upstream}/{name}_module.h"
    #include "ModuleProcessor.h"
    juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() {{
      return new lambda::ModuleProcessor(std::make_unique<lambda::{cls}>());
    }}""")
