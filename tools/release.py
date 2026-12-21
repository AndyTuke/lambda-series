#!/usr/bin/env python3
"""Makes a device's release zip, ready to attach to a GitHub release. Uploads nothing.

    python tools/release.py ebb 0.1.0                one device, version 0.1.0
    python tools/release.py ebb 0.1.0 --allow-dirty  a trial from uncommitted work

Steps, stopping at the first failure:
1. Refuses uncommitted changes (unless --allow-dirty), so the zip matches a commit.
2. Rebuilds the device from source: the workspace's layout check (if it has one), the
   Blueprint modulator gate, then the workspace's build.py.
3. Writes local/release/<slug>-<version>-<platform>-bitwig-<version>/ and its .zip:
   the device file, README.txt (from tools/release/README.txt.in: what you need, install
   steps, licence and credits), LICENSE.txt and THIRD_PARTY_LICENSES.md.
4. Prints the zip's path and SHA-256, and the checks still to do by hand before uploading.

Toolchain locations come from the same environment variables as the builds, with the
defaults on Andy's PC (docs/nitro-notes.md).
"""
from __future__ import annotations

import argparse
import datetime
import hashlib
import json
import os
from pathlib import Path
import re
import shutil
import subprocess
import sys
import zipfile

ROOT = Path(__file__).resolve().parents[1]
BLUEPRINT = Path(os.environ.get("LAMBDA_BLUEPRINT", r"D:\Dev\bitwig-devices-blueprint"))
TOOLS = Path(os.environ.get("LAMBDA_TOOLS", r"D:\Dev\tools"))
SOURCE_URL = "https://github.com/AndyTuke/lambda-series"

# Released devices: key -> workspace, the upstream module the panel symbols come from, and a
# one-line summary for the README. The device's name, file, UUID and Bitwig target are read
# from its bitwig-project.json.
DEVICES = {
    "ebb": {
        "workspace": "lambda-tides2/device",
        "module": "Tides 2",
        "summary": "A function generator modulator with four related outputs: attack-decay,\n"
                   "looping and attack-release slopes, shaped by Shape, Slope, Smoothness and\n"
                   "Shift, free-running or synced to note values, triggered by notes.",
    },
}


def run(argv: list, cwd: Path, env: dict) -> str:
    result = subprocess.run([str(a) for a in argv], cwd=cwd, env=env, capture_output=True,
                            text=True, encoding="utf-8", errors="replace")
    if result.returncode != 0:
        sys.exit(f"FAILED: {' '.join(str(a) for a in argv)}\n{result.stdout[-3000:]}\n{result.stderr[-3000:]}")
    return result.stdout


def main() -> None:
    sys.stdout.reconfigure(encoding="utf-8")
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("device", choices=sorted(DEVICES))
    parser.add_argument("version", help="release version, e.g. 0.1.0")
    parser.add_argument("--allow-dirty", action="store_true", help="allow uncommitted changes (trial zips only)")
    args = parser.parse_args()
    if not re.fullmatch(r"\d+\.\d+\.\d+", args.version):
        sys.exit("version must look like 0.1.0")

    device = DEVICES[args.device]
    workspace = ROOT / device["workspace"]
    project = json.loads((workspace / "bitwig-project.json").read_text(encoding="utf-8"))
    name, bitwig, platform = project["name"], project["target"]["bitwigVersion"], project["target"]["platform"]
    built = workspace / project["output"]["path"]
    file_name = built.name
    slug = "lambda-" + args.device

    # 1. A clean commit.
    status = subprocess.run(["git", "status", "--porcelain"], cwd=ROOT, capture_output=True, text=True).stdout
    if status.strip() and not args.allow_dirty:
        sys.exit("Uncommitted changes: commit them first, or pass --allow-dirty for a trial zip.\n" + status)
    commit = subprocess.run(["git", "rev-parse", "--short", "HEAD"], cwd=ROOT, capture_output=True, text=True).stdout.strip()
    if status.strip():
        commit += " (with uncommitted changes: TRIAL, do not publish)"

    # 2. Rebuild from source.
    env = dict(os.environ, PYTHONIOENCODING="utf-8",
               JAVA_HOME=os.environ.get("JAVA_HOME", str(TOOLS / "jdk-21.0.13.1+2")),
               RUSTUP_HOME=os.environ.get("RUSTUP_HOME", str(TOOLS / "rustup")),
               CARGO_HOME=os.environ.get("CARGO_HOME", str(TOOLS / "cargo")))
    python = BLUEPRINT / ".venv" / "Scripts" / "python.exe"
    inputs = BLUEPRINT / "local" / "host-tools" / f"{platform}-bitwig-{bitwig}" / "compiler-inputs.json"
    for needed in (python, inputs):
        if not needed.exists():
            sys.exit(f"Missing {needed} (see docs/nitro-notes.md for the toolchain setup)")
    if (workspace / "check_layout.py").exists():
        print("layout check ...")
        run([python, "check_layout.py"], workspace, env)
    print("gate ...")
    gate = run([python, BLUEPRINT / "scripts" / "modulator_preflight.py", workspace, "--compiler-inputs", inputs], workspace, env)
    if "Preflight result: PASS" not in gate:
        sys.exit("Gate did not pass:\n" + gate[-3000:])
    print("build ...")
    run([python, "build.py", "--output", built], workspace, env)
    digest = hashlib.sha256(built.read_bytes()).hexdigest()

    # 3. The package.
    short_platform = platform.split("-")[0]
    folder_name = f"{slug}-{args.version}-{short_platform}-bitwig-{bitwig}"
    out = ROOT / "local" / "release"
    stage = out / folder_name
    if stage.exists():
        shutil.rmtree(stage)
    stage.mkdir(parents=True)
    shutil.copy2(built, stage / file_name)
    title = f"{name} {args.version}"
    readme = (ROOT / "tools" / "release" / "README.txt.in").read_text(encoding="utf-8").format(
        name=name, version=args.version, underline="=" * len(title), summary=device["summary"],
        bitwig=bitwig, platform={"windows-x86_64": "Windows x64"}.get(platform, platform),
        date=datetime.date.today().isoformat(), commit=commit, file=file_name, sha256=digest,
        source_url=SOURCE_URL, module=device["module"])
    (stage / "README.txt").write_text(readme.replace("\n", "\r\n"), encoding="utf-8")
    shutil.copy2(ROOT / "LICENSE", stage / "LICENSE.txt")
    shutil.copy2(ROOT / "THIRD_PARTY_LICENSES.md", stage / "THIRD_PARTY_LICENSES.md")
    archive = out / f"{folder_name}.zip"
    with zipfile.ZipFile(archive, "w", zipfile.ZIP_DEFLATED) as z:
        for path in sorted(stage.iterdir()):
            z.write(path, f"{folder_name}/{path.name}")

    # 4. Report.
    print(f"\n{archive}\n  SHA-256 {hashlib.sha256(archive.read_bytes()).hexdigest()}")
    print(f"  {file_name}: SHA-256 {digest}, UUID {project['identity']['uuid']}")
    print("\nBefore uploading, by hand:"
          "\n- The source is public (AGPLv3): the repo, or the source offered, at " + SOURCE_URL +
          "\n- This exact file loaded and tested in Bitwig " + bitwig + " (the release test list in docs/release.md)"
          "\n- The UUID above is final: once released it never changes"
          "\n- Release notes written for the GitHub release")


if __name__ == "__main__":
    main()
