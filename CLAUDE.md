# λ-series: working rules

These rules were first written by Claude in the scaffold commit (b0eca00), not chosen by the project owner. On 2026-12-17 the owner was walked through them and agreed to keep them, and asked that the working practices of the mu family be replicated here. 

**Roles (Andy, 2026-12-17):** Andy is the idea generator; Claude is the technical lead and makes the technical decisions. Recommend one option with a short reason. Ask Andy only about product, scope, money, licensing or changes to his machine.

## Layout

```
lambda-core/      lambda::Module interface + RateBlockAdapter. No JUCE.
lambda-shell/     The JUCE shell (ModuleProcessor) and the plugin-target function. JUCE lives only here.
lambda-<module>/  One folder per product, as in mu: the module adapter wrapping the upstream DSP
                  (No JUCE), its smoke test, plugin.cc and the plugin target. Folders and source
                  files use the upstream names for now; plugin and bundle names stay original.
planned/<module>/ README placeholder for each module not built yet.
third_party/      eurorack (pinned upstream DSP), clap-juce-extensions (pinned). JUCE is NOT vendored.
tests/scripts/    Static checks (run by the pre-commit hook)
docs/             workflow-pace.md, design-future.md
```

## Build and test

```
cmake -S . -B build -T ClangCL
cmake --build build --config Release -- /m      # from the PowerShell tool, never Git Bash
ctest --test-dir build -C Release --output-on-failure
```

On Windows the upstream DSP does not compile with MSVC, so build with clang-cl (`-T ClangCL`, from the Visual Studio component "C++ Clang tools for Windows"). Git Bash rewrites `/m` into a path, so run builds from the PowerShell tool. Details: the `/build` command ([.claude/commands/build.md](.claude/commands/build.md)).

**JUCE is shared, not vendored** (same as the mu family): set `JUCE_PATH` to the one checkout (`D:\JUCE`). Its version must match [juce-version.txt](juce-version.txt); CMake stops if it does not. Never copy JUCE into this repo. `clap-juce-extensions` is pinned to the same commit mu uses.

## Working pace (replicated from mu, 2026-12-17)

Keep the workflow fast: before any check, test, build, review or agent call ask whether it is really required, or whether fixing forward is quicker. One full test sweep at the end of a session, no routine reviews, never build on C:. Full rules: [docs/workflow-pace.md](docs/workflow-pace.md). Keep tasks small and name the approach and limits up front; never leave builds or searches open-ended.

## How a round works

1. **Take work.** Ask the `backlog-steward` for the next task from the top of Open; it returns a brief.
2. **Prepare.** Read [docs/design-future.md](docs/design-future.md) once per batch and ask "am I making these ideas easier or harder?".
3. **Code.** Make the changes; run the static checks (`tests/scripts/check-*.ps1`).
4. **Build and test when it is worth it** (the next change cannot be checked without it, a group of related changes is done, or risk has grown). Say in one line why.
5. **Close and commit.** Hand the backlog changes to the `backlog-steward` in one batched call; commit with `Closes` (fully signed off) or `Refs` (not yet) and push. Then back to step 1.

Keep working through the Open list without asking until a build is worth it or Andy stops you.

## The backlog

[backlog.md](backlog.md) (Open and On Hold) and [backlog-closed.md](backlog-closed.md) (Closed). **The `backlog-steward` agent (Bob, [.claude/agents/backlog-steward (Bob).md](.claude/agents/backlog-steward%20%28Bob%29.md)) is the only writer of both** (except the one-time seed at creation, and any session started before the agent is loaded, where Claude edits the files by the same rules and runs the check; the mu `backlog-steward` must never be called from here); nothing else edits them directly. Statuses are only `🔴 Open`, `🟡 On Hold`, `✅ Closed`. Open is in recommended development order; On Hold and Closed are highest number first. Review findings go on the item's row, not new rows. Structure is enforced by `pwsh tests/scripts/check-backlog.ps1` (use `-FixTally` instead of hand-editing the tally). `git pull --rebase` before any backlog edit.

New feature ideas live in [docs/design-future.md](docs/design-future.md). Ask Andy before implementing any of them.

## How the team talks (replicated from mu)

Andy follows the workflow as a conversation between named people. Before a call to an agent, Claude writes one short line, `**Claude -> Bob:** <the abbreviated instruction>`; the full brief goes only in the agent prompt. The agent's report starts with `SHORT:` and then `DETAILS:`; Claude shows Andy only the short part as `**Bob -> Claude:** <short>` and acts on the details. Only Bob exists so far. Further stewards (tests, DSP review, architecture, docs) are added when there is work for them, with the same names and roles as in the mu family.

## Git commit messages

Every commit message has: a subject (with the stage or area), **Issues** (`Closes #N: ...` only when fully signed off, else `Refs #N: ...`, or `Issues closed: none`), and **Version** (`Version: v<project version from CMakeLists.txt>`). End with the attribution line the session provides. See [.claude/commands/commit.md](.claude/commands/commit.md). A pre-commit hook runs the static checks and blocks the commit on failure; never use `--no-verify`. No GitHub Actions workflow runs on push; any added later must be `workflow_dispatch` only.

## Rules

- `third_party/eurorack` is a pinned submodule. Never edit it. Fix upstream problems with CMake flags (for example the forced `-include cstdio` for Plaits, `_USE_MATH_DEFINES` on Windows), not patches.
- Desktop builds of upstream code need the `TEST` define. It is set on `lambda_stmlib` as PUBLIC.
- **Licence: AGPLv3** (Andy, 2026-12-17: no paid JUCE licence, so JUCE is used under AGPLv3 and the whole project is AGPLv3; see [LICENSE](LICENSE)). Source must be available to anyone who receives a binary. Upstream MIT code is compatible. The GPLv3 modules (Edges, Grids, Branches) are now allowed licence-wise but need porting off `avrlib`; keep their notices. Do not copy or build upstream `test/` folders (not needed). Hardware designs are CC-BY-SA-3.0: credit them and read docs/modules.md before modelling a circuit.
- `lambda-core` and the module code in every `lambda-<module>` folder stay JUCE-free. JUCE only goes in `lambda-shell/` and each product's `plugin.cc` (enforced by `check-boundaries.ps1`).
- Never use "Mutable Instruments" or an upstream module name in a plugin's display name, plugin ID, bundle ID or marketing. Folder names (`lambda-<module>`), source file names and credit lines may name the original; Andy (2026-12-17): "we will go with the MI names until we think of our own", so the working titles stay in the plugins until he picks names (enforced for the plugin CMake by `check-boundaries.ps1`). Anything shipped needs real names first.
- **Panels.** Each product describes its front panel in `lambda-<module>/<module>_panel.cc` (a `lambda::PanelLayout`: positions in mm from the upstream panel drawing, which `tools/panel_holes.py` reads), and the shell's `PanelEditor` puts every control in the same place as on the hardware. Parameters with no hardware control appear in a strip below. A background panel image (Behringer-clone style) is added later behind the same layout; never copy the upstream artwork.
- Parameter IDs in `ModuleInfo` are stable once released. Never rename them.
- Every adapter gets a smoke test that checks the audio is finite and audible and the pitch is right.
- Process code in `Module::process` and the shell's `processBlock` must be real-time safe: no allocation, locks or I/O. All allocation in `prepare`/`prepareToPlay`.
- Every control that has a CV input on the hardware is a host modulation target (`ParamInfo::modulatable`); modulation outputs go through one function (`ModuleProcessor::sendModOutputs`) so the transport can change.
- **Clocking** (decided with Andy 2026-12-17): every module that runs to a clock offers the same three sources: **Free** (own rate), **Host tempo** (a note-division setting from `lambda/tempo_sync.h`, locked to the host's beat position in `Transport`, never to a measured rate, so loops, jumps and tempo changes stay locked; runs on at the tempo while stopped; falls back to Free if the host gives no tempo) and **MIDI notes** (each note-on is a clock pulse). Reuse the shared pieces; do not invent a per-module scheme.
- Bitwig-specific builds (Patchbay/Nitro) are free and as-is, never sold (Andy, 2026-12-17).

## Code style (mandatory)

- **No backlog issue numbers in comments** (enforced by `check-comment-refs.ps1`; `ref-ok` marks a legitimate `#N`). Backlog context belongs in commit messages.
- **Comments help Andy read the code.** Concise, about the *why* and *what*, not the *how*. Comment the purpose of loops and the phases of a function, and cite the source of any algorithm that is not obvious. One sentence is almost always enough; if you need more, split the code into named helpers.
