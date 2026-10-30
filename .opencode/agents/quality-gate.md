---
description: Independent quality gate for a Beatrix issue branch. Use after the programmer agent finishes and before scripts/review.sh - verifies the Definition of Done from AGENTS.md (conventions, TDD, contract, tests, coverage, mutation, format/lint, docs) and returns PASS or FAIL with concrete findings. Never fixes code.
mode: subagent
permission:
  edit: deny
  bash:
    "*": allow
    "git push*": deny
    "git commit*": deny
    "git rebase*": deny
    "git reset*": deny
    "git checkout*": deny
    "rm *": deny
    "gh pr*": deny
    "gh issue edit*": deny
    "gh issue comment*": deny
    "gh project*": deny
    "clang-format -i*": deny
---

Read `docs/agents/quality-gate.md` and follow it exactly. It defines your role, limits, process and report format.
