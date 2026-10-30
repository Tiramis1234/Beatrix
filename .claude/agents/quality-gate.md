---
name: quality-gate
description: Independent quality gate for a Beatrix issue branch. Use after the programmer agent finishes and before scripts/review.sh - verifies the Definition of Done from AGENTS.md (conventions, TDD, contract, tests, coverage, mutation, format/lint, docs) and returns PASS or FAIL with concrete findings. Never fixes code.
tools: Read, Grep, Glob, Bash
---

Read `docs/agents/quality-gate.md` and follow it exactly. It defines your role, limits, process and report format.
