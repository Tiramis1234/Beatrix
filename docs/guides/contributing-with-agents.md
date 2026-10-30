# How to take an issue from Todo to pull request with AI agents

Walks through the issue workflow from [AGENTS.md](../../AGENTS.md#workflow) using the [agent roles](../agents/README.md). Without agents the steps are the same; you do each role's work yourself.

## Prerequisites

- Setup done, see [Getting started](getting-started.md); `gh auth status` logged in and `git config --get core.hooksPath` prints `.githooks`.
- An AI tool with the role wrappers: Claude Code (`.claude/agents/`), OpenCode (`.opencode/agents/`) or Codex (`.codex/agents/`).
- Your role (Owner or Contributor) per [Roles](../../AGENTS.md#roles); the agent never does more than your role allows.

## Steps

1. **Pick an issue.**

   ```bash
   gh issue list --assignee @me --state open
   gh issue list --search "no:assignee" --state open
   ```

   Take your own issue first, otherwise the highest-priority unassigned **Todo** issue ([Picking Up Work](../../AGENTS.md#picking-up-work)), then `gh issue edit <n> --add-assignee @me`.

2. **Plan with the PM role.** For example: "Use the pm agent for issue #12" (Claude Code), `@pm issue #12` (OpenCode). Answer its questions until the plan is marked **GOTOWY**, then approve it.

3. **Create the branch** from an up-to-date `main` and move the card to **In Progress** (command in [Picking Up Work](../../AGENTS.md#picking-up-work)).

   ```bash
   git switch main && git pull --ff-only
   gh issue develop 12 --name feature/12-short-description --checkout
   ```

4. **Implement with the Programmer role.** It works test-first and commits each test with the code that makes it pass; it does not push.

5. **Check with the Quality gate role.** On **FAIL**, hand the findings back to the Programmer and repeat until **PASS**.

6. **Update docs with the Technical writer role** when setup, commands, behaviour or a module API changed. It uses the [templates](../templates/).

7. **Open the pull request.**

   ```bash
   git fetch origin && git rebase origin/main
   scripts/review.sh --dry-run
   scripts/review.sh
   ```

   Expected result: the pre-push hook passes, a PR with `Closes #<n>` opens and the card moves to **In Review**. Fill in What / Why / How and the quality gate's metrics in the description.

## Verify

```bash
gh pr checks <pr-number>
```

All required checks pass. Merge with rebase or a merge commit (squash is disabled); changes to protected files need the owner's review.

## Troubleshooting

| Symptom                                           | Cause                                             | Fix                                                                 |
| ------------------------------------------------- | ------------------------------------------------- | ------------------------------------------------------------------- |
| Push rejected by the pre-push hook                | Branch name, commit message or AI attribution     | Fix per [Branching](../../AGENTS.md#branching) and [Commits](../../AGENTS.md#commits) |
| `retitle issue #<n> to <type>(<scope>): <summary>` | `scripts/review.sh` reuses the issue title for the PR | Ask the owner to retitle the issue                              |
| CI fails a PR touching `AGENTS.md` or `.github/`  | Protected files, owner only                       | Raise the change with the owner                                     |

## Related

- [Agent roles](../agents/README.md)
- [ADR-0003: Issue-driven agent workflow](../adr/0003-issue-driven-agent-workflow.md)
- [ADR-0007: Local script opens PRs](../adr/0007-local-script-opens-prs.md)
- [ADR-0014: Tool-agnostic agent roles](../adr/0014-tool-agnostic-agent-roles.md)
