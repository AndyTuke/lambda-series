# Working pace: keep it fast

Replicated from the mu-family pace rules (Andy, 2026-12-17). They exist so the work stays quick as the repo grows.

## The question to ask first

Before any check, test, build, review or agent call, ask: **"Is this really required? Is it going to be a benefit, or shall we skip it, knowing that rolling back or fixing forward will still be quicker?"** If fixing forward is quicker than the check, skip the check.

## Rules

1. **Tests.** During the day run only what is needed to decide the next step: build and run the suite of the part you touched. One full sweep (`ctest --test-dir build -C Release`) at the end of a working session.
2. **Reviews.** No routine DSP or architecture review. Read audio-thread changes carefully yourself. Call a reviewer only when Andy asks, the change is genuinely risky (new locking, allocation, lock-free structure) or a decision is truly new. One combined pass per feature, no re-review rounds for minor findings.
3. **Builds.** Build the touched target while working. Plugin builds are slow: build them when `plugin/` or the shell changed, or when Andy needs something to try. Build once after a merge, not once per step.
4. **Backlog and docs.** Batch the backlog update at the end of a round (one `backlog-steward` call), not after each step.
5. **Scope.** No large new feature while the Open list is long, unless Andy asks.
6. **Messages.** Short. No recaps of what Andy can already see. Ask Andy only what genuinely needs them (product, scope, money, licensing, changes to his machine).

## Disk

Never build or put large files on C:. Builds go on D: only (`D:\Dev\lambda-series\build`). JUCE is shared at `D:\JUCE` (one copy for every project, found through `JUCE_PATH`); never vendor another copy.
