# feat(engine): hand project snapshots to the audio thread without locks

- **Date:** 2026-11-02
- **Author:** @HeGz12
- **Issue:** #59
- **PR:** #94

## What was done

- Added `RealtimeSnapshot<T>`, a triple buffer: one writer thread publishes values and one reader thread reads the newest one wait-free, without copying, allocating or freeing.
- `Engine` keeps the project and the instruments in one snapshot. `setProject` and `setInstrument` are now safe while the engine plays; `render` takes the newest snapshot at the start of each block.
- The audio thread never destroys an instrument: a replaced one is freed on the message thread by the next change.
- Added `EngineBridge`, which listens to `ProjectDocument` and hands every change to the engine.
- Tested with an allocation-counting type and an instrument that records the thread it is destroyed on; the decision is recorded in ADR-0024.

## Interesting code

`src/engine/include/beatrix/engine/RealtimeSnapshot.h` — the writer and the reader each own one slot and only swap it with the middle one through a single atomic byte; the "fresh" bit tells the reader there is something new.

```cpp
// Writer thread; may allocate. Also frees the value it gets back from the middle slot (one the reader has left or
// never took), so an old value does not outlive the next publish().
void publish(const T& value)
{
    slots.at(back) = value;
    back = middle.exchange(static_cast<std::uint8_t>(back | freshBit), std::memory_order_acq_rel) & indexMask;
    slots.at(back) = T{};
}

// Reader thread; wait-free. The reference stays valid and unchanged until the next read().
const T& read()
{
    if ((middle.load(std::memory_order_relaxed) & freshBit) != 0)
    {
        front = middle.exchange(front, std::memory_order_acq_rel) & indexMask;
    }
    return slots.at(front);
}
```

## Notes

The `format-lint` job failed on the first push: clang-tidy 18 in CI did not see that `REQUIRE(destroyedOn.has_value())` checked the optional before `*destroyedOn`. Comparing the optional with the thread id directly fixed it. `SamplerInstrument` did not exist yet (#58), so the "replaced sample" test replaces an instrument instead.
