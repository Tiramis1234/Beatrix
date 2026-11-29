# docs: add spyoox to contributors

- **Date:** 2026-10-11
- **Author:** @spyoox
- **Issue:** #13
- **PR:** #22

## What was done

- Added a row for Marcin Siedlecki (@spyoox, Contributor) to `docs/CONTRIBUTORS.md`.
- This was the first change pushed through the full workflow: issue branch, pre-push hook, pull request and the `conventions` check.

## Interesting code

`docs/CONTRIBUTORS.md` — the new row of the contributors table.

```md
| Marcin Siedlecki | [@spyoox](https://github.com/spyoox) | Contributor |
```

## Notes

The first push failed the `conventions` check because the pull request description had no `Closes #13`. Filling in the PR template fixed it.
