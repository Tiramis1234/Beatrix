# ADR-0052: Real-time allocation tests

- **Status:** Accepted
- **Date:** 2026-12-07
- **Issue:** #120

## Context

The [real-time rules](../architecture.md#real-time-rules) say the audio thread never allocates, but only `RealtimeSnapshot::read` had a test for it; the rest relied on code review. An allocation is only visible by replacing the global `operator new`, which affects every allocation in the program, and the check has to work with GCC, Clang and MSVC.

## Decision

We will add a separate test executable, `beatrix_realtime_tests` (`tests/realtime/`), that replaces every form of the global `operator new` and `operator delete` (single and array, nothrow, aligned, sized) with versions that call `malloc` and `free` (`_aligned_malloc` on MSVC, `posix_memalign` elsewhere) and count the allocations made on the calling thread while a `RealtimeGuard` lives. The counters are trivial `thread_local` integers, so counting allocates nothing and allocations on other threads (the JUCE message thread, Catch2) are not counted.

- `guard_catches_an_allocation` and two more self-tests prove the guard counts single, array and over-aligned allocations, and only inside its scope.
- `engine_render_does_not_allocate` renders, after `prepare`, two passes of a busy pattern with samplers and synths (a synth on every step, so retriggers fade out while the next note starts), a project change while playing, previews while playing and while stopped, and `stop()`.
- `audio_callback_does_not_allocate` drives `AudioHost` through `FakeAudioDevice` with four outputs, while the project changes in the `ProjectDocument`.
- Tests read the count before leaving the guard and check it outside, because Catch2 allocates.
- The executable has its own `main` that starts JUCE, like the GUI tests, and CTest runs it everywhere `ctest` runs: `scripts/test.sh` (Linux under `xvfb-run`, and Windows), the `linux` and `windows` CI jobs. CTest label `realtime`.

The first run found one allocation: `SynthInstrument::noteOn` swapped its two filters with `std::swap`, which moves their `std::vector`s; with the MSVC debug library a moved vector allocates a debug proxy. The synth now keeps the two filters in an array and swaps their roles by flipping an index, which allocates in no build (this changes the mechanism, not the behaviour, of [ADR-0049](0049-synth-envelope-filter-and-instrument-reset.md)).

## Alternatives Considered

- **Replace `operator new` in `beatrix_tests`** — every unit test would run on the counting allocator, and a mistake in it would break unrelated tests; the issue asks for a separate executable.
- **Count with platform hooks (`malloc` hooks, `_CrtSetAllocHook`)** — different on each platform, and they miss allocators that do not go through `malloc`.
- **A sanitizer or RealtimeSanitizer (`-fsanitize=realtime`)** — needs Clang 20 and an annotated build; not available in the MSVC and GCC builds we run.
- **Count frees and locks too** — the issue asks for allocations; frees on the audio thread are covered by the existing `EngineBridgeTests` and `RealtimeSnapshotTests`, and locks have no portable hook.

## Consequences

- An allocation added on the render path, in any instrument or in the device callback, fails a test on Linux and on Windows, including the debug-only allocations of the MSVC standard library.
- The tests cover the paths they drive; a code path they do not reach (for example a new instrument type) needs its own case here.
- Locks are still checked only by code review.
- `AudioHost` handles a `nullptr` output channel, but `juce::AudioBuffer` asserts on one in debug builds and the assertion message allocates, so the callback test gives the device four valid outputs.
