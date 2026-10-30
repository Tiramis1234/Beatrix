# Agent Roles

Tool-agnostic roles for AI agents working on Beatrix issues. The role files in this directory are the single source of truth; each tool has a thin wrapper that points here. Everything in [AGENTS.md](../../AGENTS.md) still applies and wins on conflict.

| Role         | File                                 | Edits code | Purpose                                                                 |
| ------------ | ------------------------------------ | :--------: | ----------------------------------------------------------------------- |
| PM           | [pm.md](pm.md)                       |     No     | Audits the issue, collects questions for the co-author, drafts the plan |
| Programmer   | [programmer.md](programmer.md)       |    Yes     | Implements the approved plan test-first on the issue branch             |
| Quality gate | [quality-gate.md](quality-gate.md)   |     No     | Verifies the Definition of Done and returns PASS or FAIL                |
| Technical writer | [technical-writer.md](technical-writer.md) | Docs only | Writes and updates `README.md` and `docs/` from the [templates](../templates/) |

## Flow

1. **PM** reads the issue and returns questions and a plan. The orchestrating session (the agent talking to the co-author) asks the co-author the questions and reruns PM with the answers until the plan is marked **GOTOWY**.
2. The co-author approves the plan.
3. **Programmer** implements it.
4. **Quality gate** checks the branch. On **FAIL**, its findings go back to Programmer; repeat until **PASS**.
5. **Technical writer** updates `README.md` and `docs/` when the change affects setup, commands, behaviour or module APIs (quality gate check 7 flags it). Run it on its own for docs-only issues or a full documentation review.
6. The orchestrating session runs `scripts/review.sh` and fills in the PR description with the quality gate's metrics.

## Using the roles per tool

| Tool        | Wrappers                | How to call                                                                |
| ----------- | ----------------------- | -------------------------------------------------------------------------- |
| Claude Code | `.claude/agents/*.md`   | "Use the pm agent for issue #12" (or let it delegate automatically)        |
| OpenCode    | `.opencode/agents/*.md` | `@pm issue #12`, or let the primary agent delegate                         |
| Codex       | `.codex/agents/*.toml`  | "Have pm audit issue #12", then `programmer`, then `quality_gate`; docs: `technical_writer` |
| Other tools | none                    | "Act as the PM role from `docs/agents/pm.md` for issue #12"                |

To change a role, edit only the file in this directory. Wrappers hold tool-specific settings (permissions, names), not rules.
