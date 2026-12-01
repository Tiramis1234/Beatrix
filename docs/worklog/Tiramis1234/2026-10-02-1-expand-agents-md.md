# docs: expand and tighten AGENTS.md

- **Date:** 2026-10-02
- **Author:** @Tiramis1234
- **Issue:** #1
- **PR:** #2

## What was done

- Added a Local Setup section: install and authenticate `gh`, enable the repository's git hooks, and how to verify both. Agents now check this at the start of every session.
- Gathered the scattered AI attribution rules into one No AI Attribution section.
- Defined which branches TDD applies to and which are exempt (docs, config, CI, spikes), and when `git push --force-with-lease` is allowed.

## Interesting code

`AGENTS.md` — the force push rule: allowed only to your own branch, with a lease.

```md
- Never run destructive commands such as `rm -rf` or `git reset --hard` without explicit approval.
- Force pushes:
  - **Allowed:** `git push --force-with-lease` to **your own** issue branch, e.g. after rebasing on `main`.
  - **Never:** plain `--force`, force-pushing `main`, or force-pushing a branch someone else is working on.
```
