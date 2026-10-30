# Module: `model`

- **CMake target:** `model`, alias `beatrix::model` (`src/model/CMakeLists.txt`)
- **Namespace / include path:** `beatrix`, `beatrix/model/...`

## Purpose

Holds the project state: tempo, channels and their 16-step patterns, plus the product name and version. It has no audio, GUI or file I/O; playback belongs to [`engine`](engine.md) and the GUI to [`app`](app.md).

## Public API

| Type / function                    | Header                                       | Does                                                                                         |
| ---------------------------------- | -------------------------------------------- | -------------------------------------------------------------------------------------------- |
| `beatrix::stepsPerPattern`         | `src/model/include/beatrix/model/Pattern.h`  | Constant `16`: one bar of 4/4 in 1/16 notes                                                  |
| `beatrix::Pattern`                 | `src/model/include/beatrix/model/Pattern.h`  | 16 on/off steps: `isStepOn`, `setStep`, `toggleStep`; equality comparable                    |
| `beatrix::Channel`                 | `src/model/include/beatrix/model/Channel.h`  | One sequencer row; currently holds only its `Pattern` (`pattern()`)                          |
| `beatrix::Project`                 | `src/model/include/beatrix/model/Project.h`  | Tempo and the list of channels; equality comparable                                          |
| `beatrix::productName()`           | `src/model/include/beatrix/model/ProductInfo.h` | Returns `"Beatrix"`                                                                       |
| `beatrix::productVersion()`        | `src/model/include/beatrix/model/ProductInfo.h` | Returns the CMake `PROJECT_VERSION` (`BEATRIX_VERSION`), e.g. `0.1.0`                     |

Invariants a caller must know:

- **`Pattern`**: steps are indexed `0`–`15` and start off. `isStepOn` returns `false` and `setStep` / `toggleStep` do nothing for an out-of-range index.
- **`Project`**:
  - starts with `maxChannels` (8) channels, all steps off, tempo `defaultTempo` (120 BPM);
  - `setTempo` clamps to `minTempo`–`maxTempo` (40–300 BPM) and rounds to 0.1 BPM;
  - `addChannel` returns `false` when there are already 8 channels;
  - `removeChannel` returns `false` for an invalid index or the last remaining channel, and keeps the other channels in order;
  - `channel(index)` asserts (`jassert`) on an invalid index.

## Dependencies

| Depends on      | Why                                                       |
| --------------- | --------------------------------------------------------- |
| `beatrix::juce` | `juce::String` in `ProductInfo`; `jassert` in `Project`   |

Used by: `engine`, `gui` (`beatrix_gui`) and `beatrix_tests`.

## Threading and real-time rules

Not used on the audio thread yet. The planned hand-over of project snapshots to the audio thread is #59; change notifications are #54. See [Real-Time Rules](../architecture.md#real-time-rules).

## Tests

| Test file                           | Covers                                                                     |
| ----------------------------------- | -------------------------------------------------------------------------- |
| `tests/unit/PatternTests.cpp`       | Default off, set/toggle, first and last step, out-of-range steps, equality |
| `tests/unit/ProjectTests.cpp`       | Default tempo, clamping and rounding, 8 channels, add/remove rules, copies |
| `tests/unit/ProductInfoTests.cpp`   | Product name, semantic version                                             |

Part of the 90% line and branch coverage gate and of mutation testing (`beatrix_enable_coverage`, `beatrix_enable_mutation`).

## Status and open issues

Implemented: tempo, channels, step patterns (#53), product info. Planned:

- #27 – add project data model
- #54 – notify listeners when the project changes
- #55 – channel names, instruments and parameters
- #56 – mixer track state
- #45, #46 – save and open `.btx` projects
