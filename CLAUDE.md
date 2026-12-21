# λ-series: working rules

These rules were first written by Claude in the scaffold commit (b0eca00), not chosen by the project owner. On 2026-12-17 the owner was walked through them and agreed to keep them, and asked that the working practices of the mu family be replicated here. On 2026-12-18 Andy refocused the project: it is now fully a Bitwig mod (native Nitro devices loaded through Patchbay), and the JUCE plugins were removed (kept on the `archive/juce-v0.1.0` branch).

**Roles (Andy, 2026-12-17):** Andy is the idea generator; Claude is the technical lead and makes the technical decisions. Recommend one option with a short reason. Ask Andy only about product, scope, money, licensing or changes to his machine.

## Layout

```
lambda-core/          Shared by every λ device (like mu-core): builder/ (document builder, panel
                      helpers, Nitro assembler, gate shim), sksl/ (shared shaders), nitro/ (shared
                      Nitro parts, when a second device needs one). See lambda-core/README.md.
lambda-<module>/      One folder per device: port/ (C++ port checked against upstream), nitro/
                      (its Nitro DSP), device/ (workspace and build.py), tools/.
lambda-probe/         Test devices still waiting for a result. Deleted once the result is in
                      docs/nitro-notes.md (git history keeps them).
third_party/eurorack  Pinned upstream DSP (submodule). Never edited. The reference for every port.
tools/                panel_holes.py (control positions from upstream panel drawings).
tests/scripts/        Static checks (run by the pre-commit hook).
docs/                 modules.md (per-module notes), nitro-notes.md (Patchbay, toolchain and
                      research findings), ui-design.md and ui/ (Victor), design-future.md.
```

**Shared code goes in lambda-core (Andy, 2026-12-18: "avoid duplication").** Anything a second device or probe would copy (panel patterns, shaders, Nitro parts, build steps) moves to lambda-core first and is used from there. A device folder holds only what is specific to that device. Workspaces list shared shaders by relative path (`"../../lambda-core/sksl/plate.sksl"`); the gate accepts that. The one file each workspace must keep is the 8-line `nitro_ast.py` shim the gate imports.

## Target

- **Bitwig devices through Patchbay.** Each device is a `.bwdevice`, `.bwmodulator` or `.bwmodule` built from Nitro source and loaded by Patchbay's Framework: Nitro Devices. Bitwig does not load these on its own.
- **Platform: Windows x64** (Andy's machine, 2026-12-18). Linux x64 and macOS are possible later (Patchbay supports both) but each needs that platform's Bitwig JARs and a live test.
- **One exact Bitwig version and platform per build target.** Record the target (for example Windows x64, Bitwig 6.1.7) in each device's build manifest. A new Bitwig release is a new target, checked before it is claimed.
- **Port, then prove.** Each port is checked offline against the upstream C++, sample by sample where the DSP is deterministic (the approach Macro 24 used). Bitwig runs Nitro with fast-math, so allow for small drift and note it.
- **Keep factory material out of Git:** Bitwig JARs, decompiled code, keys and generated device files (as the Device Blueprints rules say).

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

[backlog.md](backlog.md) (Open and On Hold) and [backlog-closed.md](backlog-closed.md) (Closed). **The `backlog-steward` agent (Bob, [.claude/agents/backlog-steward (Bob).md](.claude/agents/backlog-steward%20%28Bob%29.md)) is the only writer of both** (except the one-time seed at creation, and any session where the agent is not available, where Claude edits the files by the same rules and runs the check; the mu `backlog-steward` must never be called from here); nothing else edits them directly. Statuses are only `🔴 Open`, `🟡 On Hold`, `✅ Closed`. Open is in recommended development order; On Hold and Closed are highest number first. Review findings go on the item's row, not new rows. Structure is enforced by `pwsh tests/scripts/check-backlog.ps1` (use `-FixTally` instead of hand-editing the tally). `git pull --rebase` before any backlog edit.

New feature ideas live in [docs/design-future.md](docs/design-future.md). Ask Andy before implementing any of them.

## How the team talks (replicated from mu)

Andy follows the workflow as a conversation between named people. Before a call to an agent, Claude writes one short line, `**Claude -> Bob:** <the abbreviated instruction>`; the full brief goes only in the agent prompt. The agent's report starts with `SHORT:` and then `DETAILS:`; Claude shows Andy only the short part as `**Bob -> Claude:** <short>` and acts on the details. Bob (backlog), Roger (researcher: Bitwig modding sources and news, [docs/bitwig-modding-sources.md](docs/bitwig-modding-sources.md); report as `**Roger -> Claude:**`) and Victor (designer: UI and graphics of the devices, `docs/ui-design.md`, `docs/ui/`; reference images of the original panels are private study only, kept in the git-ignored `local/reference/`; report as `**Victor -> Claude:**`) exist so far. Further stewards (tests, DSP review, architecture, docs) are added when there is work for them, with the same names and roles as in the mu family.

## Git commit messages

Every commit message has: a subject (with the stage or area), **Issues** (`Closes #N: ...` only when fully signed off, else `Refs #N: ...`, or `Issues closed: none`), and **Version** (`Version: v<project version from VERSION>`). End with the attribution line the session provides. See [.claude/commands/commit.md](.claude/commands/commit.md). A pre-commit hook runs the static checks and blocks the commit on failure; never use `--no-verify`. No GitHub Actions workflow runs on push; any added later must be `workflow_dispatch` only.

## Rules

- `third_party/eurorack` is a pinned submodule. Never edit it.
- **Free and as-is, never sold** (Andy, 2026-12-17). No support promise. Patchbay is not affiliated with Bitwig; say so wherever the devices are offered.
- **Licence: AGPLv3** (see [LICENSE](LICENSE)). Kept by Andy 2026-12-18 for the Bitwig version; releases are freeware. AGPLv3 needs the source available to anyone who receives a device, so the repo goes public (or source is offered) with the first release. Upstream MIT code is compatible. The GPLv3 modules (Edges, Grids, Branches) need porting off `avrlib` and keep their notices. Hardware designs are CC-BY-SA-3.0: credit them and read docs/modules.md before modelling a circuit. Check the licences of any Device Blueprints tools we copy in (some are GPL-3.0-only).
- Never use "Mutable Instruments" or an upstream module name in a device's display name, ID or marketing. Folder names (`lambda-<module>`), source file names and credit lines may name the original; Andy (2026-12-17): "we will go with the MI names until we think of our own". Anything released needs real names first.
- **Panels.** Lay each device's controls out where they are on the hardware panel (positions in mm from the upstream panel drawing, read with `tools/panel_holes.py`), scaled to Bitwig's panel grid. Never copy the upstream artwork.
- Device UUIDs and stable parameter identifiers are fixed once released. Never change them.
- Process code must be real-time safe: fixed-size state, no unbounded loops. Initialise every runtime array before it is read.
- Every control that has a CV input on the hardware is a Bitwig modulation target.
- **Mode buttons: no read-back loops** (2026-12-20). A Nitro core that reads the parameter it writes makes a loop: Bitwig honours only the first per device, and audio from anything that reads a looped parameter is dead. Nitro state is not saved. Use `lambda-core/builder/step_buttons.py` (2026-12-21, Probe Read Steps): a parameter per mode, a writer that reads nothing, a trigger per value with only the next one shown. Never draw a button's LED with a shader.
- **Clocking** (decided with Andy 2026-12-17): every module that runs to a clock offers the same three sources: **Free** (own rate), **Host tempo** (a note division locked to Bitwig's beat position, never to a measured rate, so loops, jumps and tempo changes stay locked; falls back to Free with no tempo) and **Notes** (each note-on is a clock pulse). Use one shared scheme; do not invent a per-module one.

## Code style (mandatory)

- **No backlog issue numbers in comments** (enforced by `check-comment-refs.ps1`; `ref-ok` marks a legitimate `#N`). Backlog context belongs in commit messages.
- **Comments help Andy read the code.** Concise, about the *why* and *what*, not the *how*. Comment the purpose of loops and the phases of a function, and cite the source of any algorithm that is not obvious. One sentence is almost always enough; if you need more, split the code into named helpers.
