# How to run the tests, coverage and mutation testing

Runs the same checks as the pre-push hook and CI, so a branch is green before it is pushed. The rules (TDD, thresholds) are in [AGENTS.md](../../AGENTS.md#test-driven-development).

## Prerequisites

- A working build, see [Getting started](getting-started.md).
- `xvfb-run` and `gcovr` on Linux.
- For mutation testing only: Mull for LLVM 18 (`mull-runner-18`, plugin at `/usr/lib/mull-ir-frontend-18`) and `xvfb-run` for the GUI run.

## Test suites

| Executable           | Sources                              | Contents                                                     |
| -------------------- | ------------------------------------ | ------------------------------------------------------------ |
| `beatrix_tests`      | `tests/unit/`, `tests/regression/`   | Unit and regression tests for `model` and `engine` (Catch2)  |
| `beatrix_gui_tests`  | `tests/gui/`                         | Component tests for `beatrix_gui`; own `main` starts the JUCE GUI |
| `beatrix_e2e_tests`  | `tests/e2e/`                         | Offline pattern render (#60); CTest label `e2e`. Golden WAV comparison is #48 |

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
   ```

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

## Verify

`scripts/test.sh` exits with 0, and CI on the pull request shows `conventions`, `format-lint`, `linux`, `windows` and `mutation` passing (build jobs are skipped on docs-only changes, see [architecture.md](../architecture.md#ci)).

## Troubleshooting

| Symptom                                              | Cause                                         | Fix                                                                  |
| ---------------------------------------------------- | --------------------------------------------- | -------------------------------------------------------------------- |
| `xvfb-run not found; GUI tests need it`              | Xvfb not installed                            | Fedora: `sudo dnf install xorg-x11-server-Xvfb`                      |
| GUI tests are not listed at build time               | Discovery runs when CTest runs (`PRE_TEST`), because it needs a display | Expected; run `ctest` under `xvfb-run`                  |
| `BEATRIX_MUTATION needs Mull; ... not found`         | Mull not installed or in another location     | Install Mull 18 or pass `-DBEATRIX_MULL_PLUGIN=<path>`               |
| The GUI mutation run lists mutants in `src/model` or `src/engine` | `MULL_CONFIG=mull-gui.yml` is missing, so the run used `mull.yml` | Set `MULL_CONFIG=mull-gui.yml` as in step 5 |
| Coverage looks stale                                 | Old `.gcda` files                             | `scripts/test.sh` deletes them; run it instead of `ctest` alone      |

## Related

- [ADR-0004: Test-driven development](../adr/0004-test-driven-development.md)
- [ADR-0011: GUI library and GUI test runner](../adr/0011-gui-library-and-gui-tests.md)
- [ADR-0012: CI workflow](../adr/0012-ci-workflow.md)
- [ADR-0022: Mutation testing for the GUI](../adr/0022-mutation-testing-for-the-gui.md)
- [Regression tests](../../tests/regression/README.md)
