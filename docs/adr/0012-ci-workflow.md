# ADR-0012: CI build, test and mutation workflow

- **Status:** Accepted
- **Date:** 2026-10-27
- **Issue:** #26

## Context

Only the `conventions` workflow ran in CI; nothing built or tested the code, and `windows-msvc` had never been verified (#51). ADR-0004 requires a 90% coverage gate and an 80% mutation score on changed code, and ADR-0011 left GUI tests on both operating systems to CI. The repository is private, so GitHub Actions minutes are limited (Windows minutes count double). All CI jobs are meant to be required checks, and required checks that never report block a pull request.

## Decision

- **One workflow `.github/workflows/ci.yml`** runs on pull requests to `main` and pushes to `main`. Its jobs are `format-lint`, `linux`, `windows` and `mutation`; `conventions` stays in its own workflow.
- **A `changes` job (`dorny/paths-filter`) decides what runs.** Build jobs are skipped when only docs or other non-code files change. A skipped job counts as passed for required checks, which `paths-ignore` would not give us.
- **`linux` runs `scripts/test.sh`**, the same script as the pre-push hook: a GCC build, all CTest tests (GUI tests under `xvfb-run`, and e2e tests once #48 adds them) and the 90% gcovr gate on `src/model` and `src/engine`. The Clang build is checked by `format-lint` (clang-tidy) and `mutation`.
- **`windows` uses a new `windows-ci` preset**: Ninja with MSVC from a developer shell and embedded debug info (`/Z7`), so sccache can cache objects. GUI tests run directly on the runner's desktop. `windows-msvc` (Visual Studio generator) stays the local preset.
- **`mutation` runs Mull (LLVM 18) on pull requests only.** The `BEATRIX_MUTATION` option (`linux-mutation` preset) adds the Mull IR plugin to `model` and `engine` only, so JUCE is not instrumented. `mull.yml` limits mutants to those targets; CI adds `gitDiffRef` so only lines changed against the base branch are mutated, and `mull-runner` fails below 80%.
- **Caching:** the FetchContent directory (`.deps`, JUCE and Catch2 sources and their build dirs) is cached per job and keyed on `cmake/Dependencies.cmake`; ccache (Linux) and sccache (Windows) cache compiler output. `mutation` uses no compiler cache, because cached objects would keep the mutants of an earlier diff.
- **`concurrency`** cancels superseded runs of the same pull request; pushes to `main` are never cancelled.

## Alternatives Considered

- **`paths-ignore` on the workflow** — the jobs would not report at all on docs-only PRs, and required checks would wait forever.
- **Clang + llvm-cov coverage in `linux`** — a second coverage pipeline that would differ from the local pre-push hook.
- **Visual Studio generator on Windows** — compiler caches do not work with it, so every Windows build would compile JUCE from scratch.
- **Mull on the whole build (`CMAKE_CXX_FLAGS`)** — instruments JUCE too, which makes the build much slower for no benefit.

## Consequences

- CI and the pre-push hook run the same coverage script, so a push that passes locally should pass `linux`.
- Running Mull locally needs a Mull install whose plugin path matches `BEATRIX_MULL_PLUGIN`; configuring `linux-mutation` without it fails with a clear message.
- The jobs must be added as required checks in the `main` ruleset (owner).
- If Actions minutes still run out, `windows` can be limited to pull requests (docs/architecture.md).
