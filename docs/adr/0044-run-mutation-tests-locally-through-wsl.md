# ADR-0044: Run mutation tests locally through WSL

- **Status:** Accepted
- **Date:** 2026-12-07
- **Issue:** #84

## Context

Mull runs only in the `mutation` CI job on Ubuntu ([ADR-0012](0012-ci-workflow.md)), installed from GitHub Releases ([ADR-0016](0016-install-mull-from-github-releases.md)). Mull has no Windows package (mull-project/mull#1039, cited in #84), so contributors on Windows get a mutation result only from CI, and the quality gate marks the mutation check as **NIEZWERYFIKOWANE** there. On Linux, the manual commands need Mull installed by hand.

## Decision

We will run mutation tests locally with one script, `scripts/mutation.sh`, without arguments:

- From Git Bash on Windows, it reruns itself in the WSL distribution `Ubuntu-24.04`, in the same checkout (`/mnt/c/...`), and passes the exit code through. If WSL or the distribution is missing, it prints `wsl --install -d Ubuntu-24.04` and fails.
- On Ubuntu 24.04 and in WSL, it installs the build dependencies and the pinned Mull `.deb` packages from GitHub Releases with `apt-get` when `mull-runner-18` or its plugin is missing, as the CI job does.
- It builds the `linux-mutation` preset and runs Mull with the 80% threshold on `beatrix_tests` only, over all of `src/model` and `src/engine` (no `gitDiffRef`, unlike CI and [ADR-0018](0018-mutate-files-added-by-a-pull-request.md)). The GUI run ([ADR-0022](0022-mutation-testing-for-the-gui.md)) stays in CI.
- It fails when Mull finds no mutants, because locally that means the build is not instrumented.
- The Mull version is written in both the script and `.github/workflows/ci.yml`.

## Alternatives Considered

- **Changed lines only, as in CI** — needs git in WSL, which refuses a Windows-owned checkout on `/mnt/c`; a full run also covers new files.
- **Build in the WSL filesystem** — faster, but needs a second copy of the checkout to keep in sync.
- **Read the Mull version from `ci.yml`** — couples the script to the workflow layout; two pinned lines are easier to review.

## Consequences

- Windows contributors and the quality gate get a local mutation result.
- Builds on `/mnt/c` are slower than on the WSL filesystem.
- The local score covers all code and can differ from the CI score on changed lines; the threshold on changed code is still decided by CI.
- The Mull version must be kept in sync with `ci.yml` by review.
- The Windows path can be checked only by hand on a machine with WSL; CI does not run the script.
- Linux distributions other than Ubuntu are not supported without a preinstalled Mull; the script points to WSL or an `ubuntu:24.04` container.
- The script does not delete `build/`; after changing `mull.yml`, `build/linux-mutation` must be deleted by hand.
