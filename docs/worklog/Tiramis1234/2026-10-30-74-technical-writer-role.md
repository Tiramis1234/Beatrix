# chore(agents): define the technical writer role and doc templates

- **Date:** 2026-10-30
- **Author:** @Tiramis1234
- **Issue:** #74
- **PR:** #76

## What was done

- Added the Technical writer role in `docs/agents/technical-writer.md` with wrappers for Claude Code, OpenCode and Codex.
- Added templates for module docs, guides and the status page in `docs/templates/`.

## Interesting code

`docs/agents/technical-writer.md` — the limits that keep the docs honest.

```md
- Edit documentation only: `README.md` and files under `docs/`. Never edit source, tests, build files, scripts or [protected files](../../AGENTS.md#protected-files).
- Accepted ADRs are immutable. Never edit them; write a new ADR only when the co-author asks.
- Never commit, push, open PRs, comment on issues or move board cards.
- Every statement must be backed by the code, the build files or a command you ran. Never invent behaviour, names or commands. Anything you could not check is marked **NIEZWERYFIKOWANE** in the report and left out of the docs (or clearly marked as planned).
```
