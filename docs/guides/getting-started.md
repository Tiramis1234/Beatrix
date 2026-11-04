# How to set up, build and run Beatrix

Takes a new contributor from a fresh clone to a running app and a green test suite.

## Prerequisites

- The toolchain from [Stack and Commands](../../AGENTS.md#stack-and-commands): CMake ≥ 3.25 and Ninja, Clang and GCC, `gcovr`, `clang-format`, `clang-tidy`, the X11/ALSA development packages and Xvfb on Linux; Visual Studio 2022 on Windows.
- Network access on the first configure: CMake downloads JUCE (`8.0.16-security`) and Catch2 (`v3.16.1`), see `cmake/Dependencies.cmake`.

## Steps

1. **Set up GitHub access and hooks** (once per clone).

   ```bash
   gh auth login
   gh auth refresh -s project
   git config core.hooksPath .githooks
   ```

   Expected result: `gh auth status` shows you logged in and `git config --get core.hooksPath` prints `.githooks`.

2. **Configure.**

   ```bash
   cmake --preset linux-debug
   ```

   Windows: `cmake --preset windows-msvc`.

   Expected result: a build tree in `build/linux-debug` (Ninja, Clang, Debug).

3. **Build.**

   ```bash
   cmake --build --preset linux-debug
   ```

   Windows: `cmake --build --preset windows-msvc`.

   Expected result: the app and the `beatrix_tests` and `beatrix_gui_tests` executables are built.

4. **Run the app.**

   ```bash
   build/linux-debug/src/app/app_artefacts/Debug/Beatrix
   ```

   Windows: `build\windows-msvc\src\app\app_artefacts\Debug\Beatrix.exe`.

   Expected result: a 1024 × 640 window titled `Beatrix 0.1.0` with the transport bar, the channel rack step grid and the mixer strips. Play starts the engine; there is no sample loaded yet, so the output is silence.

## Verify

```bash
xvfb-run -a ctest --preset linux-debug   # drop xvfb-run when a display is available
```

Expected result: `100% tests passed`. Before pushing, run the full gate described in the [testing guide](testing.md).

## Troubleshooting

| Symptom                                          | Cause                                         | Fix                                                                 |
| ------------------------------------------------ | --------------------------------------------- | ------------------------------------------------------------------- |
| First configure hangs or fails on `FetchContent` | No network access to GitHub                   | Configure once with network; later configures reuse `build/_deps`   |
| GUI tests fail with no display                   | Headless session                              | Run under `xvfb-run -a`                                             |
| Configure fails on missing X11/ALSA headers      | Linux development packages not installed      | Install the packages listed in [Stack and Commands](../../AGENTS.md#stack-and-commands) |
| `scripts/test.sh` not found by the hook on Windows | CMake not on the Git Bash `PATH`            | Add CMake to `PATH` as described in AGENTS.md                       |

## Related

- [Testing guide](testing.md)
- [Working with agents](contributing-with-agents.md)
- [ADR-0010: CMake, JUCE and Catch2 build stack](../adr/0010-cmake-juce-catch2-build-stack.md)
