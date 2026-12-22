# Module: `model`

- **CMake target:** `model`, alias `beatrix::model` (`src/model/CMakeLists.txt`)
- **Namespace / include path:** `beatrix`, `beatrix/model/...`

## Purpose

Holds the project state: tempo, the pattern length, channels with their names, patterns of up to 64 steps, instrument parameters and mixer tracks, the master track, plus the product name and version, and turns a project into `.btx` JSON and back. It has no audio, GUI or file I/O; playback belongs to [`engine`](engine.md) and the GUI to [`app`](app.md).

## Public API

| Type / function                    | Header                                       | Does                                                                                         |
| ---------------------------------- | -------------------------------------------- | -------------------------------------------------------------------------------------------- |
| `beatrix::maxStepsPerPattern`      | `src/model/include/beatrix/model/Pattern.h`  | Constant `64`: the steps a pattern stores, of which `Project::stepCount()` play              |
| `beatrix::Pattern`                 | `src/model/include/beatrix/model/Pattern.h`  | 64 on/off steps: `isStepOn`, `setStep`, `toggleStep`, `clear`; equality comparable           |
| `beatrix::InstrumentType`, `Waveform` | `src/model/include/beatrix/model/InstrumentParams.h` | Sampler or synth; sine, saw, square or triangle                                 |
| `beatrix::SamplerParams`, `SynthParams` | `src/model/include/beatrix/model/InstrumentParams.h` | Parameters of each instrument; equality comparable. `clamped()` returns a copy within the [ranges](../architecture.md#instruments) |
| `beatrix::MixerTrack`              | `src/model/include/beatrix/model/MixerTrack.h` | Volume, pan, mute and solo of one track; equality comparable. `clamped()` returns a copy within the [ranges](../architecture.md#mixer) |
| `beatrix::isAudible`              | `src/model/include/beatrix/model/MixerRules.h` | `isAudible(project, channelIndex)`: whether mute and solo let the channel be heard; `isAudible(track, anySoloed)` and `anyChannelSoloed(project)` check many channels with one solo scan ([ADR-0034](../adr/0034-mute-and-solo-in-the-engine.md)) |
| `beatrix::Channel`                 | `src/model/include/beatrix/model/Channel.h`  | One sequencer row: `pattern()`, `name()`, `instrument()`, `sampler()`, `synth()`, `mixer()` and their setters; equality comparable |
| `beatrix::Project`                 | `src/model/include/beatrix/model/Project.h`  | Tempo, the step count (`stepCount()`, `setStepCount()`, `allowedStepCounts`, `defaultStepCount`), the list of channels and the `master()` track; equality comparable |
| `beatrix::createDefaultProject`    | `src/model/include/beatrix/model/DefaultProject.h` | `createDefaultProject(kitDirectory)`: the mockup's channels with the drum kit files of `kitDirectory` ([ADR-0031](../adr/0031-default-project-and-sample-loading.md)) |
| `beatrix::ProjectDocument`         | `src/model/include/beatrix/model/ProjectDocument.h` | Holds the current `Project`, the single edit entry point: `modify`, `replace`; undo and redo: `undo()`, `redo()`, `canUndo()`, `canRedo()`, `beginTransaction()`, `endTransaction()`, `maxUndoSteps`; tracks unsaved changes: `isModified()`, `markSaved()`; notifies a nested `Listener` (`projectChanged`, `modifiedChanged`) |
| `beatrix::saveProjectJson`, `projectFormatVersion` | `src/model/include/beatrix/model/ProjectFile.h` | `saveProjectJson(project, projectFile)`: the project as `.btx` JSON, format version `2` ([ADR-0045](../adr/0045-btx-project-format.md), [ADR-0059](../adr/0059-pattern-length.md)) |
| `beatrix::loadProjectJson`, `ProjectLoadResult` | `src/model/include/beatrix/model/ProjectFile.h` | `loadProjectJson(json, projectFile, fileExists)`: the project, or an error, plus a warning per missing sample ([ADR-0047](../adr/0047-opening-btx-projects.md)) |
| `beatrix::productName()`           | `src/model/include/beatrix/model/ProductInfo.h` | Returns `"Beatrix"`                                                                       |
| `beatrix::productVersion()`        | `src/model/include/beatrix/model/ProductInfo.h` | Returns the CMake `PROJECT_VERSION` (`BEATRIX_VERSION`), e.g. `0.1.0`                     |

Invariants a caller must know:

- **`Pattern`**: steps are indexed `0`–`63` (`maxStepsPerPattern`) and start off; the project's step count says how many of them play. `isStepOn` returns `false` and `setStep` / `toggleStep` do nothing for an out-of-range index. `clear` turns every step off.
- **`Channel`** ([ADR-0020](../adr/0020-channel-instruments-and-naming.md)):
  - `setName` trims the name; it returns `false` and keeps the old name if the result is empty;
  - a channel created outside `Project` is named `Channel 1` and uses the sampler;
  - it keeps both parameter sets, so `setInstrument` does not change either of them;
  - `setSampler`, `setSynth` and `setMixer` store clamped values.
- **`Project`**:
  - starts with `maxChannels` (8) channels named `Channel 1` to `Channel 8`, all steps off, tempo `defaultTempo` (120 BPM) and `defaultStepCount` (16) steps;
  - `setStepCount` accepts only 16, 24, 32 or 64 and returns `false` for any other value; a shorter count keeps the steps beyond it in the patterns, so a longer count brings them back ([ADR-0059](../adr/0059-pattern-length.md));
  - `addChannel` names the new channel `Channel N` with the lowest `N` no other channel uses, so names can come back after a removal;
  - `setTempo` clamps to `minTempo`–`maxTempo` (40–300 BPM) and rounds to 0.1 BPM;
  - `addChannel` returns `false` when there are already 8 channels;
  - `removeChannel` returns `false` for an invalid index or the last remaining channel, and keeps the other channels in order;
  - `channel(index)` asserts (`jassert`) on an invalid index;
  - `setMaster` stores a clamped track; only its volume is used in the MVP ([ADR-0021](../adr/0021-mixer-track-state.md)).
- **`createDefaultProject`**: channels Kick, Snare, Closed hat, Open hat, Clap, Bass, Lead, Perc; the drum channels are samplers whose `samplePath` is the full path of `kick.wav`, `snare.wav`, `closed-hat.wav`, `open-hat.wav`, `clap.wav` and `perc.wav` in `kitDirectory`; Bass and Lead are synths with an empty path; steps off, tempo and mixer as in `Project()`. It only builds paths and does not check that the files exist.
- **`saveProjectJson`** ([ADR-0045](../adr/0045-btx-project-format.md)):
  - pure: it returns the text and reads or writes no file; the caller writes it;
  - sample paths are written relative to the directory of `projectFile`, with `/`; an empty path stays `""`, a path that is already relative is written unchanged, and a path with no relative form (another drive on Windows) is written absolute;
  - enums are written by name, both instruments' parameters for every channel, the full master track, and no GUI state;
  - the sampler's `pitchSemitones` is written as `"pitch"`; `loadProjectJson` reads a sampler without it (a file saved before #179) as pitch 0 ([ADR-0056](../adr/0056-sampler-pitch.md)).
- **`ProjectDocument`** ([ADR-0015](../adr/0015-value-type-model-and-project-document.md)):
  - `modify` and `replace` notify listeners once if the project changed, and not at all if it did not; the document already holds the new project during the callback;
  - `modify` edits a copy, so an edit that throws leaves the document unchanged;
  - a listener may remove itself during the callback;
  - `isModified()` is set by a `modify` that changed the project and cleared by `markSaved()` and by every `replace` (an opened or a new project counts as saved); listeners get `modifiedChanged(bool)` only when the flag flips, and its default does nothing ([ADR-0049](../adr/0049-unsaved-changes-prompt.md));
  - `undo()` and `redo()` restore the project from before or after a step and notify like any change; they return `false` when there is nothing to restore ([ADR-0060](../adr/0060-undo-history.md));
  - each `modify` that changes the project is one step, except inside a transaction: the outermost `endTransaction()` adds one step, if the project differs from before it. Transactions nest, and while one is open `canUndo()`, `canRedo()`, `undo()` and `redo()` are `false`;
  - at most `maxUndoSteps` (100) steps are kept, and a new step clears the redo steps;
  - `replace` clears the history and closes any open transaction; an `endTransaction()` without one is ignored;
  - after `undo()` or `redo()`, `isModified()` says whether the project differs from the last saved one;
  - the history is updated before listeners are notified;
  - a new model field must take part in `operator==`, or changes to it will not notify anyone;
  - message thread only.

## Dependencies

| Depends on      | Why                                                       |
| --------------- | --------------------------------------------------------- |
| `beatrix::juce` | `juce::String` in `ProductInfo`, `Channel` and `SamplerParams`; `juce::File` in `createDefaultProject` and `saveProjectJson`; `juce::JSON` in `saveProjectJson`; `jassert` in `Project`; `juce::ListenerList` in `ProjectDocument` |

Used by: `engine`, `gui` (`beatrix_gui`) and `beatrix_tests`.

## Threading and real-time rules

`isAudible` and `anyChannelSoloed` run on the audio thread (in `Engine::render`), so they and the `Project` accessors they call must not lock, allocate or do I/O. `ProjectDocument` and its notifications run on the message thread only; `EngineBridge` in the [engine](engine.md) hands project snapshots to the audio thread ([ADR-0024](../adr/0024-realtime-snapshot-handoff.md)). See [Real-Time Rules](../architecture.md#real-time-rules).

## Tests

| Test file                           | Covers                                                                     |
| ----------------------------------- | -------------------------------------------------------------------------- |
| `tests/unit/ChannelTests.cpp`       | Name rules, default instrument, switching keeps both parameter sets, setters clamp, equality |
| `tests/unit/InstrumentParamsTests.cpp` | Defaults, every range limit (the sampler pitch too), path and waveform unchanged by clamping |
| `tests/unit/MixerRulesTests.cpp`    | All channels heard by default, mute, additive solo, mute wins over solo, invalid index, master ignored, the track overload and `anyChannelSoloed` |
| `tests/unit/MixerTrackTests.cpp`    | Defaults, volume and pan limits, equality, channel and master tracks store clamped values |
| `tests/unit/PatternTests.cpp`       | Default off, set/toggle, first and last of the 64 steps, out-of-range steps, equality, clear |
| `tests/unit/ProjectTests.cpp`       | Default tempo, clamping and rounding, 8 channels, channel numbering, add/remove rules, the step count (default, allowed values only, hidden steps kept), copies |
| `tests/unit/ProjectDocumentTests.cpp` | Initial project, `modify` and `replace`, notify once or not at all, removing listeners, the modified flag and its notifications |
| `tests/unit/ProjectDocumentUndoTests.cpp` | Undo and redo, nothing to undo, redo cleared by a new edit, the 100 step limit, transactions (nested, without a net change, refused undo, surplus end), `replace` clearing the history, the modified flag around a save, notifications |
| `tests/unit/DefaultProjectTests.cpp` | Mockup channel names, kit paths that exist in `assets/samples` (`BEATRIX_KIT_DIR`), Bass and Lead are synths |
| `tests/unit/ProjectFileSaveTests.cpp` | Format version 2, the step count, the 64 steps of a pattern with the hidden ones, tempo and patterns, channel order and count, instrument parameters, mixer and master, relative sample paths with `/`, empty and already relative paths, the exact key set (no GUI state) |
| `tests/unit/ProjectFileLoadTests.cpp` | Round trip, the pitch round trip, a missing `"pitch"` loading as 0, the step count and the hidden steps round trip, an invalid step count, a version 1 file loading as 16 steps, rejected versions, malformed JSON, missing or mistyped values, clamping, relative paths, missing samples |
| `tests/regression/ProjectFormatV1Tests.cpp` | The version 1 fixture keeps loading, as 16 steps, and a saved copy reads back equal; the version 2 fixture (32 steps, hidden steps, a pitch) loads |
| `tests/unit/ProductInfoTests.cpp`   | Product name, semantic version                                             |

Part of the 90% line and branch coverage gate and of mutation testing (`beatrix_enable_coverage`, `beatrix_enable_mutation`).

## Status and open issues

Implemented: tempo, channels, step patterns (#53), change notifications (#54), channel names, instruments and parameters (#55), mixer track state (#56), mute and solo rules (#39), the default project (#34), saving (#45) and opening (#46) `.btx` projects, product info. Planned:

- #27 – add project data model
