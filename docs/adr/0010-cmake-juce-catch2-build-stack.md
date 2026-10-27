# ADR-0010: CMake, JUCE and Catch2 build stack

- **Status:** Accepted
- **Date:** 2026-10-27
- **Issue:** #25

## Context

Beatrix needs a build that every team member can run on Windows (MSVC, the demo platform) and Linux (development), with unit tests and a coverage gate for the pre-push hook. [docs/architecture.md](../architecture.md) fixes the stack: C++20, CMake ≥ 3.25 with presets, JUCE 8 and Catch2 v3, and three modules with the direction `app → engine → model`.

JUCE modules are CMake interface targets: every target that links one compiles the module's sources itself. Linking JUCE modules into `model`, `engine` and `app` separately would compile `juce_core` several times, with a risk of duplicate symbols and of different module options in different targets.

## Decision

- **CMake ≥ 3.25 with `CMakePresets.json`.** Presets: `linux-debug` (Ninja, Clang), `linux-coverage` (Ninja, GCC, `BEATRIX_COVERAGE=ON`) and `windows-msvc` (Visual Studio 2022, x64). Build output goes to `build/<preset>/`.
- **Dependencies through `FetchContent` with pinned tags:** JUCE `8.0.16-security` and Catch2 `v3.16.1`. No submodules or package manager.
- **All JUCE modules are built once in the static library `beatrix_juce`** (`cmake/JuceModules.cmake`), which also holds the module options: `JUCE_WEB_BROWSER=0`, `JUCE_USE_CURL=0`, WASAPI on, ASIO off unless `BEATRIX_WITH_ASIO=ON`. `model` links it publicly; `engine` links `model`; `app` and the tests link both. The module boundaries from the architecture apply to includes: `model` includes only `juce_core`, `engine` only the audio modules, and only `app` includes GUI and device modules.
- **Tests:** one Catch2 executable `beatrix_tests` holds `tests/unit/` and `tests/regression/`, registered with CTest through `catch_discover_tests`.
- **Coverage:** `scripts/test.sh` builds `linux-coverage`, runs CTest and enforces 90% line and branch coverage with `gcovr` on `src/model` and `src/engine`. `src/app` is excluded from the gate: it is a thin GUI layer without business logic and is covered by GUI E2E tests instead.
- **Style:** committed `.clang-format` (LLVM base, 4 spaces, Allman braces, 120 columns) and `.clang-tidy` (bugprone, cppcoreguidelines, modernize, performance and readability checks; warnings as errors).

## Alternatives Considered

- **Git submodule for JUCE** — needs an extra step after cloning and is easy to leave out of date; `FetchContent` pins the version in one place.
- **vcpkg or Conan** — one more tool to install on every machine, and JUCE is not packaged consistently there.
- **Link JUCE modules into each module target** — follows the module table literally, but compiles JUCE several times and risks ODR violations.
- **llvm-cov instead of gcovr** — would need a separate report step; gcovr reads GCC data directly and enforces both line and branch thresholds.

## Consequences

- The first configure downloads JUCE and builds `juceaide`, which takes a few minutes; later builds reuse `build/<preset>/_deps`. CI (#26) should cache this folder.
- `model` and its tests link the whole JUCE module set, including GUI modules, so Linux test builds need the X11, ALSA and freetype development packages.
- The include-level module boundary is a convention; reviews (and later clang-tidy or include checks) have to enforce it.
- `ProductInfo` (model) and `WindowTitle` (engine) are placeholders that prove the link chain; they get replaced as real features land (#27, #28).
- The Windows build is verified by hand until the `windows` CI job exists (#26).
