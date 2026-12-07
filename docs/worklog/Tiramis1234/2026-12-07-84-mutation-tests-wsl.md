# chore(scripts): run mutation tests from windows through wsl

- **Date:** 2026-12-07
- **Author:** @Tiramis1234
- **Issue:** #84
- **PR:** #150

## What was done

- `scripts/mutation.sh` runs Mull on `beatrix_tests` with the 80% threshold: on Ubuntu 24.04 and in WSL it installs the build dependencies and the pinned Mull 0.36.0 when they are missing, builds `linux-mutation` and fails when Mull finds no mutants.
- From Git Bash on Windows the script reruns itself in WSL `Ubuntu-24.04`, or prints `wsl --install -d Ubuntu-24.04` when the distribution is missing, so Windows contributors and the quality gate get a local mutation result.
- Docs: `docs/guides/testing.md`, `docs/agents/quality-gate.md`, `docs/architecture.md`, AGENTS.md "Stack and Commands" and ADR-0044.

## Interesting code

`scripts/mutation.sh` — `wsl.exe -l` prints UTF-16, so the NUL bytes have to go before the distribution name can be matched; `MSYS_NO_PATHCONV` keeps Git Bash from rewriting the Windows path passed to `--cd`.

```bash
case "$(uname -s)" in
    MINGW* | MSYS* | CYGWIN*)
        # wsl.exe -l prints UTF-16, so drop the NUL bytes and carriage returns before matching.
        if ! command -v wsl.exe >/dev/null ||
            ! wsl.exe -l -q 2>/dev/null | tr -d '\0\r' | grep -qx "$distro"; then
            echo "WSL distribution $distro not found; install it from PowerShell: wsl --install -d $distro" >&2
            exit 1
        fi
        # --cd takes a Windows path; MSYS_NO_PATHCONV stops Git Bash from rewriting the arguments.
        windows_dir=$(pwd -W)
        MSYS_NO_PATHCONV=1 exec wsl.exe -d "$distro" --cd "$windows_dir" -- bash scripts/mutation.sh
        ;;
esac
```

## Notes

- A clean `ubuntu:24.04` container run scored 96% on all of `src/model` and `src/engine` (562 of 583 mutants killed, 21 survived).
- Mull 0.36.0 exits with 0 on "No mutants found", so the script checks the output for it.
- The Windows path was not run on Windows; only its WSL detection was checked with a fake `wsl.exe`.
