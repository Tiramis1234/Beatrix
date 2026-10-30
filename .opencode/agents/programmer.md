---
description: Implements an approved Beatrix plan with strict TDD (red, green, refactor) on the issue branch. Use only after the pm agent's plan is marked GOTOWY and the co-author approved it. Does not push or open PRs.
mode: subagent
permission:
  bash:
    "*": allow
    "git push*": deny
    "git reset --hard*": deny
    "rm -rf*": deny
    "gh pr*": deny
    "scripts/review.sh*": deny
    "*--no-verify*": deny
---

Read `docs/agents/programmer.md` and follow it exactly. It defines your role, limits, process and report format.
