# chore(ci): build and test on linux and windows

- **Date:** 2026-10-27
- **Author:** @Tiramis1234
- **Issue:** #26
- **PR:** #64, #65, #66

## What was done

- Added `.github/workflows/ci.yml` with `format-lint`, `linux` (tests and coverage gate), `windows` (MSVC) and `mutation` (Mull, pull requests only) jobs, with cached dependencies. Decision in ADR-0012 (#64).
- Build jobs are skipped on docs-only changes through a path filter, so the required checks still report.
- `scripts/test.sh` builds and runs the tests with MSVC under Git Bash on Windows, without the coverage gate (#65), and AGENTS.md says CMake must be on the Git Bash `PATH` (#66).

## Interesting code

`.github/workflows/ci.yml` — a path filter job instead of `paths-ignore`, because a skipped job counts as passed but a workflow that never starts does not.

```yaml
  # Required checks must report even on docs-only changes, so the build jobs are skipped
  # through this filter instead of `paths-ignore` (a skipped job counts as passed).
  changes:
    runs-on: ubuntu-24.04
    outputs:
      code: ${{ steps.filter.outputs.code }}
      mutable: ${{ steps.filter.outputs.mutable }}
```

## Notes

Three PRs: the CI workflow itself (#64), then two follow-ups found while running the pre-push hook on Windows (#65, #66).
