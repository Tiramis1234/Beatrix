# How to run the tests, coverage and mutation testing

Runs the same checks as the pre-push hook and CI, so a branch is green before it is pushed. The rules (TDD, thresholds) are in [AGENTS.md](../../AGENTS.md#test-driven-development).

## Prerequisites

- A working build, see [Getting started](getting-started.md).
- `xvfb-run` and `gcovr` on Linux.
- For mutation testing only, one of:
  - Ubuntu 24.04 or WSL `Ubuntu-24.04`: nothing else; `scripts/mutation.sh` installs the build dependencies and the pinned Mull with `apt-get` (sudo) when Mull is missing.
  - Windows (Git Bash): the WSL distribution `Ubuntu-24.04`, installed from PowerShell with `wsl --install -d Ubuntu-24.04`.
  - Any other Linux, or for the manual commands and the GUI run: Mull for LLVM 18 (`mull-runner-18`, plugin at `/usr/lib/mull-ir-frontend-18`) and `xvfb-run`.

## Test suites

| Executable           | Sources                              | Contents                                                     |
| -------------------- | ------------------------------------ | ------------------------------------------------------------ |
| `beatrix_tests`      | `tests/unit/`, `tests/regression/`   | Unit and regression tests for `model` and `engine` (Catch2)  |
| `beatrix_gui_tests`  | `tests/gui/`                         | Component tests for `beatrix_gui`; own `main` starts the JUCE GUI |
| `beatrix_e2e_tests`  | `tests/e2e/`                         | Offline pattern render (#60) and the golden WAV render of `golden.btx` (#48); CTest label `e2e` |
| `beatrix_realtime_tests` | `tests/realtime/`                | No allocations on the audio thread: `Engine::render` and the `AudioHost` callback under a `RealtimeGuard`; replaces the global `operator new`, own `main` starts JUCE; CTest label `realtime` ([ADR-0052](../adr/0052-realtime-allocation-tests.md)) |

New test files must be added to `tests/CMakeLists.txt`; test names are `snake_case` behaviour names.

## Steps

1. **Run all tests quickly.**

   ```bash
   cmake --build --preset linux-debug
   xvfb-run -a ctest --preset linux-debug
   ```

   Windows: `cmake --build --preset windows-msvc` and `ctest --preset windows-msvc`.

   Expected result: `100% tests passed`.

2. **Run one test or one suite.**

   ```bash
   build/linux-debug/tests/beatrix_tests "tempo_is_clamped_to_40_and_300_bpm"
   xvfb-run -a build/linux-debug/tests/beatrix_gui_tests
   xvfb-run -a build/linux-debug/tests/beatrix_realtime_tests
   ```

   Windows: `build\windows-msvc\tests\Debug\beatrix_realtime_tests.exe`. A failing real-time test prints the number of allocations it counted; to find one, put a breakpoint in `countAllocation` in `tests/realtime/RealtimeGuard.cpp` and run the test in a debugger.

3. **Run the coverage gate** (what the pre-push hook and the `linux` CI job run).

   ```bash
   scripts/test.sh
   ```

   Expected result: builds the `linux-coverage` preset (GCC), runs all tests under `xvfb-run`, prints a `gcovr` summary for `src/model` and `src/engine`, and fails below 90% line or branch coverage. `src/app` is not part of the gate. On Windows (Git Bash) it builds and runs all tests with `windows-msvc` without the gate.

4. **Check coverage of your changed lines** (must be 100%).

   ```bash
   gcovr --root . build/linux-coverage --filter src/model/ --filter src/engine/ \
       --exclude-throw-branches --exclude-unreachable-branches --txt
   ```

5. **Run mutation testing** (CI runs it on pull requests).

   On Ubuntu 24.04, in WSL, or from Git Bash on Windows:

   ```bash
   scripts/mutation.sh
   ```

   Expected result: a mutation score of at least 80% and exit code 0. The script installs the pinned Mull if `mull-runner-18` or its plugin is missing, builds the `linux-mutation` preset (`beatrix_tests` only) and runs Mull with the 80% threshold. From Git Bash it reruns itself in WSL `Ubuntu-24.04` in the same checkout (`/mnt/c/...`), which builds slower than the WSL filesystem. See [ADR-0044](../adr/0044-run-mutation-tests-locally-through-wsl.md).

   Differences from the CI `mutation` job:

   | | `scripts/mutation.sh` | CI `mutation` job |
   | - | - | - |
   | Mutated code | All of `src/model` and `src/engine` | Only lines changed against `main` (`gitDiffRef`, [ADR-0018](../adr/0018-mutate-files-added-by-a-pull-request.md)) |
   | Test executables | `beatrix_tests` | `beatrix_tests` and `beatrix_gui_tests` |
   | Mull finds no mutants | Fails | Passes |

   The local score can therefore differ from the CI score; the threshold on changed code is decided by CI. The Mull version is pinned in both the script and `.github/workflows/ci.yml` ([ADR-0016](../adr/0016-install-mull-from-github-releases.md)); keep them in sync.

   Manual commands, also for the GUI run (needs Mull and `xvfb-run`):

   ```bash
   cmake --preset linux-mutation
   cmake --build --preset linux-mutation --target beatrix_tests beatrix_gui_tests
   mull-runner-18 --mutation-score-threshold 80 build/linux-mutation/tests/beatrix_tests
   MULL_CONFIG=mull-gui.yml xvfb-run -a mull-runner-18 --mutation-score-threshold 80 build/linux-mutation/tests/beatrix_gui_tests
   ```

   Expected result: a mutation score of at least 80% in each run. `beatrix_tests` uses `mull.yml` and scores `src/model` and `src/engine`; `beatrix_gui_tests` uses `mull-gui.yml` and scores `src/app` without `src/app/Main.cpp` ([ADR-0022](../adr/0022-mutation-testing-for-the-gui.md)).

6. **Check format and lint** of changed C++ files.

   ```bash
   clang-format --dry-run --Werror <files>
   clang-tidy -p build/linux-debug <files>
   ```

7. **Regenerate the golden WAV** only after a change that is meant to alter the sound (synth, mixer, exporter, kit, project format). The golden render test fails until you do, and it never writes the file itself.

   ```bash
   scripts/render-golden.sh
   ```

   Commit `tests/e2e/golden/golden.wav` with the reason in the pull request ([ADR-0053](../adr/0053-golden-wav-render-test.md)). The tolerance is in `tests/e2e/GoldenRender.h`.

## Verify

`scripts/test.sh` exits with 0, and CI on the pull request shows `conventions`, `format-lint`, `linux`, `windows` and `mutation` passing (build jobs are skipped on docs-only changes, see [architecture.md](../architecture.md#ci)).

## Troubleshooting

| Symptom                                              | Cause                                         | Fix                                                                  |
| ---------------------------------------------------- | --------------------------------------------- | -------------------------------------------------------------------- |
| `xvfb-run not found; GUI tests need it`              | Xvfb not installed                            | Fedora: `sudo dnf install xorg-x11-server-Xvfb`                      |
| GUI tests are not listed at build time               | Discovery runs when CTest runs (`PRE_TEST`), because it needs a display | Expected; run `ctest` under `xvfb-run`                  |
| `BEATRIX_MUTATION needs Mull; ... not found`         | Mull not installed or in another location     | Install Mull 18 or pass `-DBEATRIX_MULL_PLUGIN=<path>`               |
| The GUI mutation run lists mutants in `src/model` or `src/engine` | `MULL_CONFIG=mull-gui.yml` is missing, so the run used `mull.yml` | Set `MULL_CONFIG=mull-gui.yml` as in step 5 |
| `WSL distribution Ubuntu-24.04 not found` (Git Bash) | WSL or the distribution is not installed | From PowerShell: `wsl --install -d Ubuntu-24.04`, then run the script again |
| `Mull for LLVM 18 not found and apt-get is missing` | Linux other than Ubuntu (e.g. Fedora) without Mull | Run the script in WSL `Ubuntu-24.04` or in an `ubuntu:24.04` container: `podman run --rm -it -v "$PWD":/src ubuntu:24.04` |
| `Mull found no mutants; delete build/linux-mutation ...` | The build is not instrumented, e.g. a stale `build/linux-mutation` or a changed `mull.yml` (Ninja does not track it) | Delete `build/linux-mutation` and run the script again |
| `sudo` asks for a password in WSL | First run installs Mull and the build dependencies with `apt-get` | Enter the password of your WSL user |
| Coverage looks stale                                 | Old `.gcda` files                             | `scripts/test.sh` deletes them; run it instead of `ctest` alone      |

## Related

- [ADR-0004: Test-driven development](../adr/0004-test-driven-development.md)
- [ADR-0011: GUI library and GUI test runner](../adr/0011-gui-library-and-gui-tests.md)
- [ADR-0012: CI workflow](../adr/0012-ci-workflow.md)
- [ADR-0022: Mutation testing for the GUI](../adr/0022-mutation-testing-for-the-gui.md)
- [ADR-0044: Run mutation tests locally through WSL](../adr/0044-run-mutation-tests-locally-through-wsl.md)
- [ADR-0052: Real-time allocation tests](../adr/0052-realtime-allocation-tests.md)
- [Regression tests](../../tests/regression/README.md)
