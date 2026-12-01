# docs(agents): add windows commands to programmer and quality gate

- **Date:** 2026-11-02
- **Author:** @Tiramis1234
- **Issue:** #78
- **PR:** #79

## What was done

- Added the Windows build, test and clang-tidy commands to the Programmer and Quality gate roles.
- On Windows the quality gate marks coverage and mutation as not verified locally, since they run only on Linux and in CI.

## Interesting code

`docs/agents/quality-gate.md` — what the gate may and may not claim on Windows.

```md
   - Windows (Git Bash): `scripts/test.sh` builds and runs all tests with `windows-msvc` (equivalent: `cmake --preset windows-msvc && cmake --build --preset windows-msvc && ctest --preset windows-msvc`), without `xvfb-run` and without the coverage gate. Mark both coverage checks as **NIEZWERYFIKOWANE**: they run only on Linux and in the `linux` CI job.
   - Windows: the mutation preset is Linux-only. Mark this check as **NIEZWERYFIKOWANE**; the result comes from the `mutation` CI job.
```
