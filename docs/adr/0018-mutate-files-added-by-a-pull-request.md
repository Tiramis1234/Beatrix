# ADR-0018: Mutate files added by a pull request

- **Status:** Accepted
- **Date:** 2026-11-02
- **Issue:** #85

## Context

The `mutation` job limits Mull to lines changed against the base branch through `gitDiffRef` (ADR-0012). Mull 0.36.0 builds that diff with `diff_tree_to_workdir` and does not include untracked files, so a file missing from the ref is left out of the diff and its mutants are skipped. A pull request that only adds source files reports "No mutants found" and passes, so the 80% threshold does not apply to new code.

## Decision

We will point `gitDiffRef` at a temporary commit instead of the base branch. The job builds it from the base branch plus an empty copy of each file the pull request adds, so every line of those files counts as changed. The commit stays in the job's local clone and is never pushed.

## Alternatives Considered

- **Drop `gitDiffRef` and mutate all of `src/model` and `src/engine`** — simple, but the score would no longer describe the changed code, and a pull request could fail on code it did not touch.
- **Wait for a fix in Mull** — leaves new code without the check for an unknown time.
- **Pass the added files through `includePaths`** — needs the changed-lines filter off for those files, and mixes two ways of selecting code.

## Consequences

- New files now count toward the 80% threshold, so pull requests that used to pass with "No mutants found" can fail on surviving mutants.
- "No mutants found" now means the pull request changes no mutable lines in `src/model` or `src/engine`.
- The workaround can be removed if Mull starts including files missing from the ref. Check this when raising the Mull version.
- A renamed file counts as added, so all of its lines are mutated.
