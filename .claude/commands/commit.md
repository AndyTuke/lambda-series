Stage and commit the current changes with a properly-formatted λ-series commit message, then push. Use $ARGUMENTS as the subject/summary hint if given; otherwise derive it from the diff.

## Gather

1. `git status` + `git diff` (and `git diff --staged`).
2. Read the project version from `CMakeLists.txt` (`project(... VERSION x.y.z)`).
3. Ask the `backlog-steward` to match the changes to issue numbers and say which have every applicable sign-off. You do not edit the backlog.

## Message format (mandatory)

1. **Subject** with the stage or area when the work maps to one.
2. **Issues** — one `Closes #N: <one-line description>` per item resolved and fully signed off; `Refs #N: <what this commit did>` for an item still waiting; `Issues closed: none` for docs/tooling with no item.
3. **Version** — a `Version: v<project version>` line.

End with the attribution line the session provides.

```
Plugin shell: VST3, CLAP and Standalone for the Plaits module

Closes #1: generic JUCE shell builds and passes the host-style test
Refs #2: still needs a real-DAW check

Version: v0.1.0

<attribution line from the session>
```

## Commit and push

- Commit to `main` directly (repo convention for now). Stage the relevant files, commit, then `git push`.
- Single-quoted heredoc for the message.
- **Never** use `--no-verify` or skip signing. If the pre-commit hook fails, fix the cause.
- No GitHub Actions workflow runs on push; none exist yet, and any added later must be `workflow_dispatch` only.

## After

Hand the `backlog-steward` the issues this commit closes and the `Refs` items, plus the version, so it moves them and runs `check-backlog.ps1`. If it changes the files, commit that in a follow-up.
