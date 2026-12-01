# chore(agents): add agent orchestration roles

- **Date:** 2026-10-30
- **Author:** @Tiramis1234
- **Issue:** #72
- **PR:** #73

## What was done

- Defined three agent roles in `docs/agents/`: PM (audits the issue and drafts the plan), Programmer (implements it test-first) and Quality gate (checks the Definition of Done).
- Added thin wrappers for Claude Code, OpenCode and Codex that point to the shared role files. Decision in ADR-0014.

## Interesting code

`.claude/agents/pm.md` — a wrapper holds only tool settings; the rules live in one place for every tool.

```md
---
name: pm
description: Project manager for Beatrix issues. Use first, before any code is written - reads a GitHub issue, checks it against AGENTS.md, lists every open question for the co-author, and drafts the implementation and test plan. Read-only; never edits files or changes GitHub state.
tools: Read, Grep, Glob, Bash
---

Read `docs/agents/pm.md` and follow it exactly. It defines your role, limits, process and report format.
```
