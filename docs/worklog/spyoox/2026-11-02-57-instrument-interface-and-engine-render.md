# feat(engine): render active steps through an instrument interface

- **Date:** 2026-11-02
- **Author:** @spyoox
- **Issue:** #57
- **PR:** #93

## What was done

- Added the `Instrument` interface (`prepare`, `update`, `noteOn`, `noteOff`, `render`) that the sampler and the synth are built against.
- Added `Engine`: it renders a project block by block, splits each block at the `StepClock` events and starts the instrument of every channel whose step is on, on the exact sample of the step.
- A note lasts one step: `noteOff` comes at the next step start, before the `noteOn` of the same sample.
- `play()` and `stop()` only touch atomics, so the transport can be driven from the message thread while the audio thread renders.
- Tested with a `FakeInstrument` that records every call with its sample position.
- Recorded the decision in ADR-0023.

## Interesting code

`src/engine/src/Engine.cpp` — `stop()` does not touch the clock, which belongs to the audio thread; it only asks for a restart that `render()` handles at the start of the next block.

```cpp
void Engine::play()
{
    if (!playing)
    {
        playhead = 0;
        playing = true;
    }
}

void Engine::stop()
{
    playing = false;
    restartRequested = true;
}
```

## Notes

An instrument that ignores `noteOff` (the one-shot sampler) can finish its old tail after the next `play()`. This is documented in ADR-0023 instead of adding `Instrument::reset()`, which would have changed the contract the waiting issues rely on.
