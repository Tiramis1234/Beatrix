# docs: add architecture and name the project beatrix

- **Date:** 2026-10-11
- **Author:** @Tiramis1234
- **Issue:** #17
- **PR:** #18

## What was done

- Named the project **Beatrix** and wrote `docs/architecture.md`: MVP scope, stack (C++20, JUCE 8, CMake, Catch2), the three modules and their dependency direction, real-time rules, features and the CI plan.
- Linked it from the README and AGENTS.md.

## Interesting code

`docs/architecture.md` — the real-time rules every later engine and GUI issue follows.

```md
- The audio thread never locks, allocates, or does I/O.
- The GUI sends changes to the engine through a lock-free FIFO or atomically swapped immutable snapshots of the model.
- Meters and the playhead are published from the audio thread through atomics; the GUI polls them at ~30 Hz.
- The engine runs without an audio device: it renders into buffers on demand. This drives both unit tests and offline export.
- The engine works at whatever sample rate and block size it is given; nothing is hardcoded to 44.1 kHz.
- Clock, randomness, and file I/O are injected so units can be tested in isolation.
```
