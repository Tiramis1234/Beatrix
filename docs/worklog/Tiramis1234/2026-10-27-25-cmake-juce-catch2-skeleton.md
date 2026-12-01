# chore: set up cmake, juce and catch2 skeleton

- **Date:** 2026-10-27
- **Author:** @Tiramis1234
- **Issue:** #25
- **PR:** #50

## What was done

- Set up the build: CMake presets, JUCE 8 and Catch2 v3 through `FetchContent`, `.clang-format`, `.clang-tidy` and warning flags.
- Created the `model`, `engine` and `app` targets with a first tested function each way (`productName`, `windowTitle`) and an app that opens a window.
- Added `scripts/test.sh`, run by the pre-push hook: tests plus a 90% line/branch coverage gate on `src/model` and `src/engine`. Decision in ADR-0010.

## Interesting code

`cmake/JuceModules.cmake` — JUCE is compiled once into one library instead of into every target.

```cmake
# JUCE modules are interface targets that compile their sources into every target linking them.
# Building them once into a single static library keeps model, engine, app and tests free of
# duplicate JUCE symbols and guarantees one set of module options across the whole project.
add_library(beatrix_juce STATIC)
add_library(beatrix::juce ALIAS beatrix_juce)
```
