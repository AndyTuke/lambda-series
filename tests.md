# Tests

Pass/fail tracking for the λ-series devices. Bugs and features go in [backlog.md](backlog.md).

The 0.1.0 JUCE test suites were removed with the plugins (see the `archive/juce-v0.1.0` branch).

## Automated

| Test | What it checks | Last result |
|---|---|---|
| `check-backlog.ps1` (tests/scripts) | Backlog structure and tally | Run before each backlog commit |
| `check-comment-refs.ps1` (tests/scripts) | No backlog numbers in source comments | Run before each source commit |

Each device adds an offline reference check against the upstream C++ and a Device Blueprints preflight report here.

## Manual (in Bitwig)

None yet. Each device gets a short live check: loads through Patchbay, modulates a target, every control responds, project reload restores its state.
