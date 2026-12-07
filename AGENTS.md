# AGENTS.md

This file defines the working standards for human and AI contributors to **Beatrix**.

> **Only the repository owner may change this file or `CLAUDE.md`.** See [Protected Files](#protected-files).

## AI Agent Rules

These apply to every AI agent (Claude, Codex, Gemini, ChatGPT, Copilot, etc.). The human you are working with is your **co-author**.

- **Check your environment first.** At the start of every session, verify that `gh` is installed and authenticated and that git hooks are enabled (see [Local Setup](#local-setup)). If anything is missing, set it up with your co-author's approval before doing anything else.
- **Your role is your co-author's role.** Never do anything their [role](#roles) does not allow, even if asked. If a task needs a higher role, stop and tell your co-author.
- **Always start in plan mode.** Explore read-only, then present a plan and wait for your co-author's approval before editing files, creating branches, or running anything that changes state. In Claude Code this is the default via `.claude/settings.json`; other agents must follow it manually.
- **Ask, don't assume.** Ask as many clarifying questions as needed before planning. Whenever anything is ambiguous — requirements, scope, naming, approach, acceptance criteria, test cases — ask instead of guessing. This applies during implementation too, not only at the start.
- **Work from the Contract and Files sections.** Use exactly the names, signatures and paths the issue gives (see [Issue Sections](#issue-sections)). If the contract has to change, agree the change in a comment on the issue with the assignees of the issues under **Blocks** before changing it.
- **Only work on issues assigned to your co-author.** If none are open, self-assign the next one by [priority](#picking-up-work). If asked to work on anything else, point that out and ask before proceeding.
- **Follow TDD strictly** (see [Test-Driven Development](#test-driven-development)). Never write production code before a failing test requires it.
- **Never** add [AI attribution](#no-ai-attribution).
- **Never** bypass checks (`--no-verify`, disabling hooks, skipping tests, lowering thresholds).

### Agent Roles

Work on an issue can be split between the roles defined in [docs/agents/](docs/agents/README.md): **PM** (clarifies the issue and drafts the plan), **Programmer** (implements the approved plan test-first), **Quality gate** (checks the Definition of Done) and **Technical writer** (keeps the documentation up to date). Claude Code, OpenCode and Codex load them as subagents; in other tools, follow the role file directly.

## No AI Attribution

AI tools (Claude, Gemini, Codex, ChatGPT, Copilot, etc.) are never credited anywhere in this repository: no `Co-Authored-By` trailers in commits, no "Generated with ..." footers or co-author lines in PR titles and descriptions, and no attribution in issues or comments. The pre-push hook and CI reject commits and PRs that contain it.

## Roles

Every contributor has a role. An AI agent has exactly the role of its co-author — no more.

| Action                                                | Owner | Contributor |
| ----------------------------------------------------- | :---: | :---------: |
| Create issues                                         |  Yes  |     No      |
| Assign issues, manage the board                       |  Yes  |     No      |
| Comment on issues                                     |  Yes  |     Yes     |
| Work on issues assigned to them, move their own cards |  Yes  |     Yes     |
| Self-assign the highest-priority unassigned issue     |  Yes  |     Yes     |
| Open and review pull requests                         |  Yes  |     Yes     |
| Merge their own PR once required checks pass          |  Yes  |     Yes     |
| Change [protected files](#protected-files)            |  Yes  |     No      |
| Change repository settings, roles, branch protection  |  Yes  |     No      |

Additional roles: _TBD — defined by the owner._

To determine your co-author's role:

```bash
gh repo view --json owner --jq .owner.login   # repository owner
gh api user --jq .login                       # your co-author
```

If the logins match, the role is **Owner**; otherwise it is **Contributor** unless listed differently above. If unsure, ask.

## Scope

- Keep changes small, targeted, and directly tied to the requested outcome.
- Do not refactor unrelated code in the same change.
- Preserve existing behavior unless the task explicitly requires a behavior change.
- Treat public interfaces (APIs, CLI, data formats) as product surface area; do not make incidental contract changes.

## Workflow

1. Pick an issue assigned to you (or your co-author), or self-assign the next one by priority (see [Picking Up Work](#picking-up-work)).
2. Read the issue and its comments in full; ask about anything unclear.
3. Plan the change **including the test plan** (which unit, e2e, and regression tests) and get it approved before editing.
4. Create a dedicated branch for the issue from an up-to-date `main` (see [Branching](#branching)) and move the card to **In Progress**.
5. **Red:** write failing tests derived from the acceptance criteria.
6. **Green:** write the minimum code to make them pass.
7. **Refactor:** clean up with all tests green. Repeat 5–7 until every acceptance criterion is covered.
8. Run the full suite with coverage and mutation testing; close any gaps.
9. Update docs when setup, run commands, or behavior changed.
10. Add an ADR when the change introduces new functionality or an architectural decision (see [Architecture Decision Records](#architecture-decision-records-adr)).
11. Add a work log entry for the issue (see [Work Log](#work-log)).
12. Pull the latest `main` into your branch and fix any conflicts or failures (see [Pull Requests](#pull-requests)).
13. Run `scripts/review.sh` from the issue branch. It pushes (the [pre-push hook](#local-setup) checks conventions and tests), opens a pull request from the PR template with `Closes #<n>`, and moves the card to **In Review**. Then fill in the PR description. Use `--dry-run` to preview.

## Local Setup

Every contributor — human or agent — needs this once per machine/clone. Agents check it at the start of every session.

1. **Install the GitHub CLI** (`gh`), used for issues, branches, PRs, and role checks:

   ```bash
   winget install --id GitHub.cli   # Windows
   brew install gh                  # macOS
   ```

   Linux: see [cli.github.com](https://cli.github.com/).

2. **Authenticate** (interactive — agents ask their co-author to run it):

   ```bash
   gh auth login
   gh auth refresh -s project   # needed for the project board
   ```

3. **Enable the repository's git hooks:**

   ```bash
   git config core.hooksPath .githooks
   ```

Verify:

```bash
gh auth status                    # logged in
git config --get core.hooksPath   # prints .githooks
```

The `pre-push` hook blocks pushes to `main` and runs [`scripts/check-conventions.sh`](scripts/check-conventions.sh) (branch name, commit messages, AI attribution). If `scripts/test.sh` exists, it also runs it. CI runs the same checks, so a push that skips the hook still fails review.

## Stack and Commands

C++20, JUCE 8, CMake ≥ 3.25 with presets, Catch2 v3 — see [ADR-0010](docs/adr/0010-cmake-juce-catch2-build-stack.md) and [docs/architecture.md](docs/architecture.md#platforms-and-stack).

| Purpose                      | Command |
| ---------------------------- | ------- |
| Install dependencies         | Fedora: `sudo dnf install cmake ninja-build gcc-c++ clang clang-tools-extra gcovr alsa-lib-devel freetype-devel fontconfig-devel libX11-devel libXrandr-devel libXinerama-devel libXcursor-devel libXext-devel libXcomposite-devel mesa-libGL-devel xorg-x11-server-Xvfb`; Ubuntu: see `LINUX_DEPS` in `.github/workflows/ci.yml`; Windows: Visual Studio 2022 (Desktop development with C++) and CMake ≥ 3.25 on the Git Bash `PATH` (a standalone install, or add Visual Studio's `Common7/IDE/CommonExtensions/Microsoft/CMake/CMake/bin`) so `scripts/test.sh` and the pre-push hook find it. JUCE and Catch2 are fetched by CMake. |
| Build                        | `cmake --preset linux-debug && cmake --build --preset linux-debug` (Windows: `windows-msvc`) |
| Run the app                  | `build/linux-debug/src/app/app_artefacts/Debug/Beatrix` (Windows: `build\windows-msvc\src\app\app_artefacts\Debug\Beatrix.exe`) |
| Unit + regression + GUI tests | `ctest --preset linux-debug` (Windows: `windows-msvc`); headless Linux: `xvfb-run -a ctest --preset linux-debug` |
| E2E tests                    | TBD (#48) |
| Coverage report              | `scripts/test.sh` — GCC build, all tests (GUI tests under `xvfb-run`), fails below 90% line/branch on `src/model` and `src/engine`; on Windows (Git Bash) it builds and runs all tests with `windows-msvc`, without the coverage gate |
| Mutation tests               | `scripts/mutation.sh` (Ubuntu 24.04/WSL, installs the pinned Mull if missing; from Git Bash on Windows it runs through WSL `Ubuntu-24.04`; `beatrix_tests` only, all of `src/model` and `src/engine`). Manually, also for the GUI run, with Mull for LLVM 18 (`mull-18`) and `xvfb-run`: `cmake --preset linux-mutation && cmake --build --preset linux-mutation --target beatrix_tests beatrix_gui_tests && mull-runner-18 --mutation-score-threshold 80 build/linux-mutation/tests/beatrix_tests && MULL_CONFIG=mull-gui.yml xvfb-run -a mull-runner-18 --mutation-score-threshold 80 build/linux-mutation/tests/beatrix_gui_tests` (config in `mull.yml` and `mull-gui.yml`) |
| Format and lint              | `clang-format --dry-run --Werror <files>`, `clang-tidy -p build/linux-debug <files>` |

Layout: `src/model`, `src/engine` (one CMake target each), `src/app` (the `beatrix_gui` library with all GUI code, plus the `app` executable with only `Main.cpp`), `tests/unit/`, `tests/regression/` (`beatrix_tests`), `tests/gui/` (`beatrix_gui_tests`, its own `main` initialises the JUCE GUI), `tests/e2e/`. JUCE modules are compiled once in the `beatrix_juce` library (`cmake/JuceModules.cmake`).

`scripts/test.sh` is run by the pre-push hook and by the `linux` CI job. CI (`.github/workflows/ci.yml`, [ADR-0012](docs/adr/0012-ci-workflow.md)) also runs `format-lint`, `windows` (`windows-ci` preset) and `mutation` (pull requests only); build jobs are skipped on docs-only changes.

## Task Board

Tasks are tracked as GitHub issues on the project's kanban board (GitHub Projects).

Project board: <https://github.com/users/Tiramis1234/projects/2>

| Column          | Meaning                                    |
| --------------- | ------------------------------------------ |
| **Todo**        | Ready to be picked up                      |
| **In Progress** | Branch created, work ongoing               |
| **In Review**   | PR open, waiting for review                |
| **Done**        | PR merged, issue closed                    |

Rules:

- **Only the repository owner creates issues.** Issues opened by anyone else are closed automatically. Everyone else raises bugs, ideas, and proposals with the owner, who decides whether to create an issue.
- Only work on issues **assigned to you** (agents: assigned to your co-author). Never take an issue assigned to someone else; take an unassigned one only as described in [Picking Up Work](#picking-up-work).
- If the issue lacks clear acceptance criteria, ask the owner before starting.
- Keep the card's column in sync with the actual state of the work.

### Priority, Size and Estimate

Every issue starts with these fields (the issue templates require them). The owner fills them in when creating the issue and sets the matching board fields.

| Field         | Values                                           | Meaning                              |
| ------------- | ------------------------------------------------ | ------------------------------------ |
| **Priority**  | `Must`, `Should`, `Could`                        | Must have, should have, nice to have |
| **Size**      | `1`, `2`, `3`, `5`, `8`, `13`, `20`, `40`, `100` | Planning Poker difficulty            |
| **Estimate**  | Hours                                            | Expected time to finish              |
| **Rationale** | Text                                             | Why this size and estimate           |

**Velocity** of a sprint is the sum of **Size** of the issues that reached **Done** in it.

### Issue Sections

So that people and agents can work in parallel without guessing names, files or tests, issues also carry these sections (feature and task templates; bugs use Depends on, Files and Test plan):

| Section        | Meaning                                                                                   |
| -------------- | ----------------------------------------------------------------------------------------- |
| **Depends on** | Issues that must be merged first; also set as GitHub "blocked by" relationships           |
| **Blocks**     | Issues waiting for this one                                                               |
| **Contract**   | Exact classes, functions and types the issue creates or relies on                         |
| **Files**      | Where the code and tests go                                                               |
| **Test plan**  | Test names (`snake_case`) mapped to the acceptance criteria; for bugs, the regression test |

A contract change is agreed in a comment on the issue with the assignees of the issues under **Blocks**.

### Picking Up Work

1. Finish the issues already assigned to you first.
2. When you have none open, take the **unassigned** **Todo** issue with the highest priority (`Must` before `Should` before `Could`; on a tie, the one higher in the Todo column). Do not skip a free higher-priority issue.
3. Assign yourself, then create the branch and move the card to **In Progress**:

   ```bash
   gh issue edit 12 --add-assignee @me
   ```

Useful `gh` commands (requires `gh auth login`; board commands also need `gh auth refresh -s project`):

```bash
gh issue list --assignee @me --state open      # my assigned issues
gh issue list --search "no:assignee" --state open  # unassigned issues to pick from
gh issue view 12 --comments                    # read issue 12 and its discussion
gh issue view 12 --json assignees,projectItems # check assignee and board status
gh issue develop 12 --name feature/12-user-login --checkout  # branch linked to the issue
scripts/review.sh                              # push, open PR, move card to In Review
```

Move a card (here issue 12 to **In Progress**):

```bash
item=$(gh project item-list 2 --owner Tiramis1234 --limit 1000 --format json --jq '.items[] | select(.content.number==12) | .id')
gh project item-edit --project-id PVT_kwHOB15U784BlbR9 --id "$item" \
  --field-id PVTSSF_lAHOB15U784BlbR9zhkINfQ --single-select-option-id 02a32946
```

Status option ids: Todo `ef39650f`, In Progress `02a32946`, In Review `7a829419`, Done `363108a7`.

Other board fields (set the same way; for **Estimate** use `--number <hours>` instead of `--single-select-option-id`):

| Field        | Field id                         | Option ids                                                                                                                        |
| ------------ | -------------------------------- | --------------------------------------------------------------------------------------------------------------------------------- |
| **Priority** | `PVTSSF_lAHOB15U784BlbR9zhlN6-4` | Must `861a5384`, Should `4e66d3c7`, Could `93348bbd`                                                                              |
| **Size**     | `PVTSSF_lAHOB15U784BlbR9zhlN6-8` | 1 `533c2182`, 2 `12d6a854`, 3 `da41aeb9`, 5 `c7b0614f`, 8 `e37633bf`, 13 `bbae0402`, 20 `b57b3caf`, 40 `8041af49`, 100 `f6ffaafb` |
| **Estimate** | `PVTF_lAHOB15U784BlbR9zhlN7BM`   | Number (hours)                                                                                                                    |

## Test-Driven Development

All production code is written test-first.

**Applies to:** production code — `feature/`, `bugfix/`, `hotfix/`, `refactor/`, and `test/` branches. **Exempt:** documentation, configuration, and CI-only changes (`docs/`, most `chore/`), and throwaway code on `spike/` and `research/` branches. Exempt changes still must not break existing tests.

**Cycle:**

1. **Red** — write a test for the next small piece of behavior. Run it and confirm it fails for the expected reason.
2. **Green** — write the minimum code to make it pass.
3. **Refactor** — improve code and tests while everything stays green.

**Rules:**

- No production code without a failing test that requires it.
- Every acceptance criterion in the issue maps to at least one test (unit, e2e, or regression — whichever fits).
- Every commit leaves the suite green: commit a test together with the code that makes it pass.
- Never delete, skip, or weaken a test to make it pass. Never lower coverage or mutation thresholds without owner approval.
- Tests are deterministic, isolated, and fast. Unit tests do not touch the real network, clock, filesystem, or randomness — inject or fake them.
- Test names describe behavior (`rejects_expired_token`, not `test_1`).

**Test types:**

| Type           | Purpose                                           | Required for                                 | Default location    |
| -------------- | ------------------------------------------------- | -------------------------------------------- | ------------------- |
| **Unit**       | One function/module in isolation                  | All new or changed logic                     | `tests/unit/`       |
| **E2E**        | Full user flows through the running application   | Every new or changed user-facing flow        | `tests/e2e/`        |
| **Regression** | Reproduce a fixed bug so it can never return      | Every bug fix — the failing test comes first | `tests/regression/` |
| **Mutation**   | Prove the tests actually catch faults in the code | All changed production code (run in CI)      | tool config         |

Use the stack's conventional layout if it differs from the defaults above, and record it in [Stack and Commands](#stack-and-commands).

**Coverage targets** (enforced in CI once the stack is set up):

- **100% line and branch coverage on new and changed code.**
- Project-wide minimum: 90% line and branch coverage.
- Mutation score on changed code: at least 80%. Surviving mutants are killed with new tests or justified in the PR.
- Coverage exclusions need an inline justification and a mention in the PR description.

**Where checks run:**

| Check                        | Pre-push  | CI  |
| ---------------------------- | :-------: | :-: |
| Conventions                  |    Yes    | Yes |
| Unit + regression + coverage |    Yes    | Yes |
| E2E                          | On demand | Yes |
| Mutation                     | On demand | Yes |

## Branching

`main` is the only long-lived branch. It is always releasable, and CI/CD runs on it. There are no `develop`, `release`, or other permanent branches.

- Never commit or push directly to `main`; all changes land through pull requests.
- One short-lived branch per GitHub issue, created from an up-to-date `main`.
- Keep branches short-lived: merge as soon as the issue is done, then delete the branch.
- Rebase on or merge `main` to stay current; do not branch off other feature branches.

Format: `<type>/<issue-number>-<short-description>` (lowercase, kebab-case). Enforced by the pre-push hook and CI.

| Type        | Use for                                                     | Example                          |
| ----------- | ----------------------------------------------------------- | -------------------------------- |
| `feature/`  | New functionality                                           | `feature/12-user-login`          |
| `bugfix/`   | Fixing a bug                                                | `bugfix/34-null-session-crash`   |
| `hotfix/`   | Urgent fix for a broken `main`                              | `hotfix/56-broken-build`         |
| `refactor/` | Code restructuring without behavior change                  | `refactor/78-split-auth-service` |
| `docs/`     | Documentation only                                          | `docs/90-setup-guide`            |
| `test/`     | Adding or fixing tests only                                 | `test/91-login-coverage`         |
| `chore/`    | Tooling, config, dependencies, CI                           | `chore/92-add-linter`            |
| `spike/`    | Time-boxed throwaway prototype to test feasibility          | `spike/93-websocket-poc`         |
| `research/` | Investigating options; outcome is a written finding or ADR  | `research/94-auth-providers`     |

Spike and research branches answer a question rather than ship a feature. Record the outcome in the issue, and in an ADR when it leads to a decision. Spike code is not merged as-is; production code is rewritten test-first on a `feature/` branch.

## Commits

- One logical change per commit.
- Include only relevant files in each commit.
- Use [Conventional Commits](https://www.conventionalcommits.org/) format (enforced by the pre-push hook and CI):

  ```
  <type>(<scope>): <summary>
  ```

  - `type`: `feat`, `fix`, `refactor`, `docs`, `test`, `chore`, `style`, `perf`, `ci`, `build`
  - `scope`: optional; the affected area/module, only when it adds clarity
  - `summary`: imperative mood, lowercase, no trailing period, ideally under 50 characters

  Examples:

  ```
  feat(auth): add login endpoint
  fix(parser): handle empty input
  docs: update setup instructions
  ```

- Keep commit messages minimal — a single subject line. No body is needed; the full context (why, how, verification) belongs in the pull request description.
- No AI attribution — see [No AI Attribution](#no-ai-attribution).

## Pull Requests

- **Before opening a PR, pull the latest `main` into your branch and fix any problems:**

  ```bash
  git fetch origin
  git rebase origin/main   # or: git merge origin/main
  ```

  Resolve any conflicts, rerun the tests and convention checks, and fix every failure before pushing. Never open a PR with conflicts or failing checks. If `main` moves while the PR is open and causes conflicts or CI failures, repeat this and fix them.

  After a rebase, update your already-pushed branch with `git push --force-with-lease` (see [Safety Rules](#safety-rules)).
- One PR per issue/branch. The description must contain `Closes #<n>`, where `<n>` is the issue number in the branch name; CI rejects it otherwise.
- Title follows the same format as commits: `<type>(<scope>): <summary>`.
- Fill in [the PR template](.github/pull_request_template.md). The description carries the detail the commits omit:
  - **What** changed
  - **Why** it changed
  - **How** it was verified, including tests added and coverage / mutation results
  - **Remaining gaps** or follow-ups, if any
- No AI attribution — see [No AI Attribution](#no-ai-attribution).
- Merge with **rebase** or a **merge commit** — not squash — so one-logical-change commits are preserved. Squash merging is disabled.
- `main` accepts changes only through PRs. A PR can merge once the required `conventions` check passes and the branch is up to date with `main`; no approval is required, except that changes to [protected files](#protected-files) need the owner's approval. The author merges their own PR.

## Protected Files

Only the **repository owner** may change:

- `AGENTS.md`, `CLAUDE.md`
- `.github/` (templates, workflows, `CODEOWNERS`)
- `.claude/settings.json`
- `.githooks/`, `scripts/check-conventions.sh`

CI fails any PR from someone else that touches them, and `CODEOWNERS` requires the owner's review. Agents: do not edit these unless your co-author is the owner (see [Roles](#roles)). If you think a rule should change, raise it with the owner.

## Coding Standards

- Prefer readability over cleverness.
- Follow existing project style and structure.
- Avoid introducing new dependencies unless clearly justified.
- Add comments only when logic is non-obvious.
- Prefer focused changes over broad rewrites.
- Never hardcode secrets; use environment variables and keep an example template (e.g. `.env.example`) up to date.

## Safety Rules

- Never run destructive commands such as `rm -rf` or `git reset --hard` without explicit approval.
- Force pushes:
  - **Allowed:** `git push --force-with-lease` to **your own** issue branch, e.g. after rebasing on `main`.
  - **Never:** plain `--force`, force-pushing `main`, or force-pushing a branch someone else is working on.
- Do not overwrite unrelated user-authored changes.
- If unexpected repo changes appear and they affect the current task, pause and confirm direction.
- Do not silently change migrations, auth behavior, or public contracts outside the requested scope.

## Documentation

- Project documentation lives in `docs/`.
- Update `README.md` when setup, run commands, environment variables, or behavior changes.
- Keep docs concise, operational, and command-focused.
- Prefer documenting actual current behavior over aspirational architecture.

## Architecture Decision Records (ADR)

ADRs live in `docs/adr/` and record why the project is built the way it is.

- Add an ADR when a change:
  - introduces new functionality or a new module/component
  - adds or replaces a dependency, framework, or external service
  - changes architecture, data model, public contracts, or infrastructure/CI/CD
  - makes a non-obvious trade-off future contributors should know about
- Skip ADRs for bug fixes, small refactors, and docs-only changes.
- Copy [docs/adr/template.md](docs/adr/template.md) to `docs/adr/NNNN-short-title.md`, using the next free 4-digit number.
- Commit the ADR in the same PR as the change it describes and add it to the index in [docs/adr/README.md](docs/adr/README.md).
- ADRs are immutable once accepted. To change a decision, write a new ADR and mark the old one `Superseded by ADR-NNNN`.

## Work Log

The work log in `docs/worklog/` records what each person did, when, and on which task ([ADR-0039](docs/adr/0039-per-person-work-log.md)).

- Every issue gets one entry, committed in the same PR as the work.
- Copy [docs/worklog/template.md](docs/worklog/template.md) to `docs/worklog/<github-login>/YYYY-MM-DD-<issue>-short-title.md`, where the login is the issue's assignee and the date is the day the PR is opened.
- Fill in the task name (the issue title), date, issue, PR, what was done and one interesting code fragment from the change (docs-only work may show a short excerpt instead).
- Add a row (date, issue, task, link) to your table in [docs/worklog/README.md](docs/worklog/README.md), newest first.
- AI agents draft the entry for their co-author, who checks it before the PR is opened.

## Definition of Done

A change is complete when:

- The issue was assigned to you (or your co-author) or self-assigned by priority, the work stayed within your role, and the plan was approved.
- Requested behavior is implemented on its own issue branch.
- For production code ([exemptions](#test-driven-development)): written test-first; unit tests cover all new logic, e2e tests cover user-facing flows, bug fixes include a regression test; coverage on new and changed code is 100% and mutation testing meets the threshold (or gaps are justified).
- Documentation is updated when needed.
- An ADR is added when the change introduces new functionality or an architectural decision.
- A work log entry for the issue is added and indexed in `docs/worklog/README.md`.
- The branch is up to date with `main`, with no conflicts.
- Commits follow the commit conventions, the pre-push hook and CI pass.
- A PR is open, linked to the issue, with the template filled in, and the card is in **In Review**.
- The diff is focused and reviewable.
