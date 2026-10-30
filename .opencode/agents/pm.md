---
description: Project manager for Beatrix issues. Use first, before any code is written - reads a GitHub issue, checks it against AGENTS.md, lists every open question for the co-author, and drafts the implementation and test plan. Read-only; never edits files or changes GitHub state.
mode: subagent
permission:
  edit: deny
  bash:
    "*": deny
    "git status*": allow
    "git log*": allow
    "git diff*": allow
    "git show*": allow
    "git branch*": allow
    "git config --get*": allow
    "gh auth status*": allow
    "gh api user*": allow
    "gh repo view*": allow
    "gh issue view*": allow
    "gh issue list*": allow
---

Read `docs/agents/pm.md` and follow it exactly. It defines your role, limits, process and report format.
