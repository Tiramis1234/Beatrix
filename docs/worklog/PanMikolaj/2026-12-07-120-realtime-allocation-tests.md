# test(engine): prove the audio thread never allocates or locks

- **Date:** 2026-12-07
- **Author:** @PanMikolaj
- **Issue:** #120
- **PR:** #PR_NUMBER

## What was done

- Added `beatrix_realtime_tests` (`tests/realtime/`): it replaces every form of the global `operator new` and `delete` and counts the allocations made on the calling thread inside a `RealtimeGuard`.
- Self-tests prove the guard counts single, array and over-aligned allocations, and only inside its scope.
- `engine_render_does_not_allocate` plays a busy pattern with samplers and synths, project changes, previews and `stop()`; `audio_callback_does_not_allocate` drives `AudioHost` through `FakeAudioDevice`.
- The tests found an allocation: a synth retrigger swapped its filters with `std::swap`, which allocates in the MSVC debug library. The synth now swaps the filters' roles by index.
- Documented in `docs/guides/testing.md` and ADR-0052; CTest runs the executable on Linux and Windows.

## Interesting code

`tests/realtime/RealtimeGuard.cpp`: the replaced `operator new` only bumps a `thread_local` counter while a guard is alive on this thread, so counting allocates nothing and other threads are ignored.

```cpp
thread_local int activeGuards = 0;
thread_local int allocationCount = 0;

void countAllocation() noexcept
{
    if (activeGuards > 0)
    {
        ++allocationCount;
    }
}

void* allocate(std::size_t size)
{
    countAllocation();
    void* memory = std::malloc(std::max<std::size_t>(size, 1));
    if (memory == nullptr)
    {
        throw std::bad_alloc();
    }
    return memory;
}
```

## Notes

- The first allocations found in the `AudioHost` callback came from a debug assertion in `juce::AudioBuffer` for a `nullptr` output channel that the test passed; the assertion message allocates. The test now uses four valid outputs, and ADR-0052 records it.
- Locks are not checked by a test: there is no portable hook for them.
