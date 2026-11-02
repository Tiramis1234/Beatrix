# ADR-0016: Install Mull from GitHub Releases

- **Status:** Accepted
- **Date:** 2026-11-02
- **Issue:** #82

## Context

The `mutation` job (ADR-0012) installed Mull from the project's Cloudsmith repository. Cloudsmith now returns `402 Payment Required` because the Mull project used up its free download allowance, so the job fails in every pull request that changes code, before anything is built. The Mull author does not plan a paid plan and recommends the `.deb` packages from GitHub Releases ([mull-project/mull#1189](https://github.com/mull-project/mull/issues/1189)).

## Decision

We will install Mull 0.36.0 from GitHub Releases, with the version fixed in `.github/workflows/ci.yml`. Since 0.36.0 this takes two packages for `ubuntu-24.04`: `mull`, with `mull-runner`, and `mull-18`, with the LLVM 18 plugin. `mull-18` depends on the exact same version of `mull`, so both are installed in one `apt-get install` command.

## Alternatives Considered

- **Stay on Cloudsmith** — downloads fail and the Mull project does not plan to lift the limit.
- **Disable the `mutation` job** — removes the mutation check that the working standards require.
- **Keep our own copy of the packages (mirror or CI cache)** — protects against GitHub outages but adds upkeep the project does not need yet.

## Consequences

- The job no longer depends on the Cloudsmith allowance, but it does depend on GitHub Releases being available.
- Mull no longer updates by itself. Raising the version is a deliberate edit of the install step.
- `mull-runner-18` is deprecated in 0.36.0 in favour of `mull-runner`, but still installed. The job keeps the old name for now; move to `mull-runner` when raising the version.
- The change of source does not change what Mull mutates. In 0.36.0 `gitDiffRef` skips files that do not exist in the base ref, so a pull request that only adds new files reports "No mutants found". A fix is a separate decision.
