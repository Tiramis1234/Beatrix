# ADR-0053: The golden WAV render test

- **Status:** Accepted
- **Date:** 2026-12-08
- **Issue:** #48

## Context

The unit tests check the engine piece by piece and `PlaybackRenderTests.cpp` checks a pattern of two in-memory samples. Nothing checked a whole project the way a user hears it: a `.btx` file ([ADR-0045](0045-btx-project-format.md)), real sample files, sampler and synth channels, the mixer and the exporter ([ADR-0043](0043-offline-wav-export.md)). The architecture ([architecture.md](../architecture.md#testing)) asks for a headless golden render: render offline and compare with a committed WAV within a tolerance, where only a dedicated script writes the golden files. The CI jobs `linux` (GCC) and `windows` (MSVC) must both pass with one golden file.

## Decision

- `tests/e2e/projects/golden.btx` has three sampler channels (kick, snare, closed hat from `assets/samples/`, by relative path) and two synth channels (a square bass and a saw lead), with different gains, pans and volumes, at 150 BPM.
- `tests/e2e/GoldenRender.h` / `.cpp` (the static library `beatrix_golden`) loads the project with `loadProjectJson`, loads each sampler channel's file with `SampleLoader` at 44.1 kHz, renders 2 loops with `WavExporter` into memory and decodes WAVs. A missing file, a project that does not parse or a sample that is missing or unreadable is an error, never a warning, so a channel cannot silently drop out of the render.
- `tests/e2e/GoldenRenderTests.cpp` renders the project and compares it with `tests/e2e/golden/golden.wav`. The test only reads the golden file. Its tests also prove it can fail (moving one step, or raising one channel by 0.5 dB, must exceed the tolerance) and check the golden file itself (sampler and synth channels, 44.1 kHz stereo, audible, covers both loops), so an empty or truncated golden file cannot pass.
- The tolerance is **1e-4 of full scale (−80 dBFS) on the largest absolute sample difference**. The exporter writes 24-bit samples, a step of 1.2e-7, and the same binary renders the same bytes. MSVC and GCC differ in the last bits of `sin`, `cos` and the filter, which stays orders of magnitude below the tolerance. A change that someone can hear is far above it: raising one channel by 0.1 dB gives 3.8e-3 and moving one step gives 0.6. A shorter buffer is compared as if it were followed by silence, because the exporter ends the tail at the first block below −90 dB and a last-bit difference could move that end by one block; a tail that differs by more than the tolerance still fails.
- `beatrix_render_golden` (`tests/e2e/RenderGolden.cpp`) renders a project to a WAV file with the same code, and `scripts/render-golden.sh` builds and runs it for `golden.btx`. It is the only writer of `tests/e2e/golden/`. Run it when a change is meant to alter the sound, and commit the new file with the reason.
- The test is in `beatrix_e2e_tests` with the CTest label `e2e`, so `ctest` in `scripts/test.sh`, the `linux` job and the `windows` job run it with no workflow change.

## Alternatives Considered

- **Compare bytes** — fails across compilers and for every harmless change of the last bit.
- **Compare RMS or a spectrum** — tolerant of a moved or missing hit, which is the failure the test exists to catch.
- **Make the project self-contained with its own tiny samples** — independent of the kit, but a second set of binary files; using the kit means a change to a kit file shows up as a golden failure, which is what a user would hear too.
- **A golden file per platform** — hides a real difference between the platforms.

## Consequences

- The golden file is 0.9 MB of binary in git; each regeneration adds that again to the history, so regenerate it only for a deliberate change.
- A change of the kit samples, the synth, the mixer, the pan law, the exporter or the project format fails the test until the golden file is regenerated.
- The golden file was rendered on Windows (MSVC). If the `linux` job ever fails within the same order of magnitude as the tolerance, the tolerance in `GoldenRender.h` is the one place to change, with a new ADR.
