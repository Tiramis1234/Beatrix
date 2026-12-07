# fix(githooks): run tests without the hook's git environment

- **Date:** 2026-12-07
- **Author:** @Tiramis1234
- **Issue:** #149
- **PR:** #158

## What was done

- The pre-push hook now drops git's repository-local variables before running `scripts/test.sh`.
- A push from a fresh worktree can fetch JUCE again; before, it failed with `Failed to checkout tag: '8.0.16-security'`.

## Interesting code

`.githooks/pre-push` — git itself lists the variables to drop, so none is hardcoded.

```bash
if [[ -f "$root/scripts/test.sh" ]]; then
  # git exports GIT_DIR etc. to hooks; CMake's FetchContent clones must not inherit them
  unset $(git rev-parse --local-env-vars)
  bash "$root/scripts/test.sh"
fi
```
