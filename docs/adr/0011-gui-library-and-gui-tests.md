# ADR-0011: GUI library and GUI test runner

- **Status:** Accepted
- **Date:** 2026-10-27
- **Issue:** #51

## Context

All GUI code lived in the `app` executable (`src/app/Main.cpp`). Tests cannot link an executable, and `beatrix_tests` uses `Catch2WithMain`, which never starts the JUCE message manager or desktop that components need. Every GUI issue (#28, #29, #31, #36, #60, #45, #61) needs component tests, and those issues should be able to run in parallel without editing the same files. On headless Linux (CI, SSH) there is no X display for JUCE to connect to.

## Decision

- **`src/app` builds two targets:** the static library `beatrix_gui` (`beatrix::gui`, headers in `src/app/include/beatrix/gui/`, sources in `src/app/src/`) holds all GUI code; the `app` executable keeps only `Main.cpp` (`Application` and `MainWindow`) and links `beatrix::gui`.
- **`MainComponent` owns `TransportBar`, `ChannelRack` and `MixerView`,** each in its own file, so later issues edit only their own component. The contract is in #51; changes to it are agreed there.
- **A second test executable `beatrix_gui_tests`** (`tests/gui/`) has its own `main` that creates `juce::ScopedJuceInitialiser_GUI` and then runs Catch2. It is registered with CTest through `catch_discover_tests` with `DISCOVERY_MODE PRE_TEST`, so listing the tests (which starts the JUCE GUI) happens when CTest runs, not at build time.
- **GUI tests run headless on Linux through `xvfb-run`:** `scripts/test.sh` always wraps CTest in `xvfb-run -a` and fails with a clear message when it is missing. Plain `ctest --preset linux-debug` uses the developer's display.
- **`src/app` stays outside the coverage gate** (ADR-0010).

## Alternatives Considered

- **GUI tests inside `beatrix_tests`** — would force a custom `main` and a display on every unit test run, including the pure `model` and `engine` tests.
- **Link `Main.cpp` into the tests** — `START_JUCE_APPLICATION` defines its own `main`, so it cannot be linked into a test runner.
- **Default `catch_discover_tests` (post-build discovery)** — runs the test binary at build time, which fails on machines without a display.
- **Use the existing display when there is one** — tests would open windows on the developer's screen and behave differently locally and in CI.

## Consequences

- New GUI components go into `beatrix_gui`, and their tests into `tests/gui/`.
- Linux needs `xorg-x11-server-Xvfb` (Fedora) or `xvfb` (Debian/Ubuntu) to run `scripts/test.sh` and the pre-push hook.
- CI (#26) runs `beatrix_gui_tests` under `xvfb-run` in the `linux` job and directly in the `windows` job.
- GUI code has no coverage gate; component tests are the safety net.
