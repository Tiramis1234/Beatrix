# Architecture

> **Status: MVP target, partly implemented.** Agreed on 2026-10-11. The build, CI, test setup, the main window layout, the core project model, the engine (clock, sampler, sample file loading, synth with envelope and filter, volume, pan, mute and solo) and playback through the audio device exist; saving and opening `.btx` files and WAV export exist. See [status.md](status.md) for what is done and [modules/](README.md#modules) for the code as it is. Decisions are recorded in ADRs as they get implemented (see [docs/adr/](adr/README.md)).

**Beatrix** is a step-sequencer DAW in the spirit of FL Studio, written in C++ with JUCE 8. It is an internal team project: private repository, no license, not distributed outside the team.

## MVP Scope

| In                                                     | Out (post-MVP)                                  |
| ------------------------------------------------------ | ----------------------------------------------- |
| Step sequencer (channel rack)                          | Piano roll, playlist / arrangement              |
| Sampler and subtractive synth                          | VST/plugin hosting, automation                  |
| Mixer (volume, pan, mute, solo, meters)                | Effects (EQ, reverb, delay, ...)                |
| Transport (play/stop, tempo)                           | Recording, audio input, MIDI input              |
| Project save/load (`.btx`)                             | Swing, time signatures other than 4/4           |
| WAV export                                             | ASIO                                            |

## Platforms and Stack

| Area          | Choice                                                                                  |
| ------------- | --------------------------------------------------------------------------------------- |
| Target        | Windows (official target and demo platform); code stays cross-platform, Linux for dev  |
| Language      | C++20                                                                                   |
| Framework     | JUCE 8.0.x, pinned tag, pulled via CMake `FetchContent`                                 |
| Build         | CMake ≥ 3.25 with `CMakePresets.json`                                                   |
| Compilers     | MSVC (Visual Studio 2022) on Windows; GCC / Clang on Linux                              |
| Style         | Committed `.clang-format` and `.clang-tidy`; warnings as errors in CI                   |
| Unit tests    | Catch2 v3 via `FetchContent`, run through CTest                                         |
| Coverage      | gcov / llvm-cov + `gcovr` (line and branch) on Linux CI                                 |
| Mutation      | Mull on Linux CI; locally `scripts/mutation.sh` (Linux/WSL, Windows through WSL)        |
| Naming        | Namespace `beatrix`, project file extension `.btx`                                      |

## Modules

Three CMake targets with a strict dependency direction:

```
app  ──▶  engine  ──▶  model
```

| Module       | Kind           | Responsibility                                                                                        | Depends on                                                    |
| ------------ | -------------- | ----------------------------------------------------------------------------------------------------- | ------------------------------------------------------------- |
| **`model`**  | static library | Project state (tempo, pattern, channels, instruments, mixer), edit commands, undo/redo, `.btx` serialization | `juce_core`                                                   |
| **`engine`** | static library | Transport/clock, sequencer, instruments, mixer, offline render to WAV                                 | `model`, `juce_audio_basics`, `juce_dsp`, `juce_audio_formats` |
| **`app`**    | static library `beatrix_gui` + executable | JUCE GUI and audio device wiring; thin, no business logic. All components live in `beatrix_gui`; the executable holds only `Main.cpp` | `engine`, `model`, JUCE GUI and device modules               |

### Real-Time Rules

- The audio thread never locks, allocates, or does I/O.
- The GUI sends changes to the engine through a lock-free FIFO or atomically swapped immutable snapshots of the model.
- Meters and the playhead are published from the audio thread through atomics; the GUI polls them at ~30 Hz.
- The engine runs without an audio device: it renders into buffers on demand. This drives both unit tests and offline export.
- The engine works at whatever sample rate and block size it is given; nothing is hardcoded to 44.1 kHz.
- Clock, randomness, and file I/O are injected so units can be tested in isolation.

## Features

### Sequencer

- One looping pattern of 16 (default), 24, 32 or 64 steps, chosen per project ([ADR-0059](adr/0059-pattern-length.md)); each step is a 1/16 note (16 steps are one bar of 4/4). Steps beyond a shorter length are kept, but not played.
- Each step is on or off; no per-step velocity, pitch, or length.
- Tempo 40–300 BPM, 0.1 BPM resolution.
- Up to 8 channels; each channel has a name, one instrument, and its own mixer track.
- Transport: play, stop (returns to step 1), playhead on the current step.

### Instruments

**Sampler (one-shot)**

- One audio file per channel (WAV, AIFF, FLAC), resampled to the device rate on load.
- Plays start to end; a retrigger cuts the previous voice.
- Parameters: gain, pitch (±24 semitones).
- A small CC0 drum kit ships in `assets/samples/`.

**Synth (monophonic subtractive)**

- One oscillator: sine, saw, square, triangle (polyBLEP anti-aliasing on saw and square).
- ADSR amp envelope, low-pass state-variable filter (cutoff, resonance), gain.
- Per-channel note (default C3); gate length is one step; retrigger restarts the envelope with a short declick.

**Parameters**

Each channel keeps the parameters of both instruments, so switching the type keeps the other instrument's settings. The model clamps values to these ranges.

| Parameter            | Range                          | Default        |
| -------------------- | ------------------------------ | -------------- |
| Sampler `samplePath` | any path, relative or absolute | empty (silent) |
| Sampler `gainDb`     | −60 (= −∞) … +6 dB             | 0              |
| Sampler `pitchSemitones` | −24 … +24 semitones        | 0              |
| Synth `waveform`     | sine, saw, square, triangle    | saw            |
| Synth `attackMs`     | 0–2000                         | 5              |
| Synth `decayMs`      | 0–5000                         | 200            |
| Synth `sustain`      | 0–1                            | 0.7            |
| Synth `releaseMs`    | 0–5000                         | 100            |
| Synth `cutoffHz`     | 20–20000                       | 5000           |
| Synth `resonance`    | 0–1                            | 0.2            |
| Synth `gainDb`       | −60 (= −∞) … +6 dB             | 0              |
| Synth `note`         | MIDI 0–127                     | 48 (C3)        |

Note convention: MIDI 48 = C3, middle C = C4 = 60.

### Mixer

- One track per channel plus a master track; routing is fixed.
- Per track: volume (−∞ to +6 dB, smoothed), constant-power pan, mute, solo (additive), peak meter.
- Master: volume and peak meter with clip indicator; no hidden limiter.
- No effects in the MVP; every track and the master have an empty effect chain that runs before volume and pan ([ADR-0050](adr/0050-per-track-effect-chain-slot.md)).
- The model clamps volume to −60 to +6 dB (−60 dB means silence) and pan to −1 (hard left) to +1 (hard right). Defaults: 0 dB, centre, mute and solo off.

### Audio Device

- Windows: WASAPI shared mode by default. ASIO is disabled (`BEATRIX_WITH_ASIO=OFF`).
- Linux: ALSA / JACK (PipeWire provides both).
- Device, sample rate, and buffer size are chosen in an Audio Settings dialog (JUCE `AudioDeviceSelectorComponent`) and stored in user settings, not in the project file.
- Output only.

## Project File (`.btx`)

Schema and saving: [ADR-0045](adr/0045-btx-project-format.md). Opening: [ADR-0047](adr/0047-opening-btx-projects.md).

- JSON, read and written with `juce::JSON`.
- Mandatory `"formatVersion"`, currently `2` (version 2 added `"stepCount"` and the 64 steps per pattern, [ADR-0059](adr/0059-pattern-length.md)). Version 1 files still load, as 16 steps. An unknown or newer version fails to load with a clear error. Every format change adds a migration with a regression test.
- Stores tempo, the pattern per channel, instrument type and parameters, sample paths relative to the project file, and mixer state.
- Does not store GUI layout or window positions.
- A missing sample loads as a silent channel with a warning in the UI.

## WAV Export

- Offline render through the same engine path as playback, faster than real time.
- WAV, 24-bit PCM, 44.1 kHz (default) or 48 kHz.
- Length: N pattern loops (default 4) plus a tail until the output drops below −90 dB, capped at 5 s.
- Runs on a background thread with progress and cancel; the GUI never blocks.

## GUI

Single main window, thin layer over `model` and `engine`. Layout and visual design follow the [UI mockup](ui/README.md).

## Testing

Follows the TDD rules in [AGENTS.md](../AGENTS.md#test-driven-development).

| Type       | How                                                                                                                                 | Location            |
| ---------- | ----------------------------------------------------------------------------------------------------------------------------------- | ------------------- |
| Unit       | Catch2 tests per module                                                                                                             | `tests/unit/`       |
| Regression | Catch2 tests reproducing fixed bugs, including `.btx` migrations                                                                    | `tests/regression/` |
| E2E        | Headless golden render: build or load a project, render offline, compare with a committed golden WAV within a tolerance            | `tests/e2e/`        |
| GUI        | Catch2 component tests in `beatrix_gui_tests` (own `main` with the JUCE GUI initialised, `xvfb-run` on headless Linux)            | `tests/gui/`        |
| E2E (GUI)  | In-process JUCE component tests with a fake audio device: simulated clicks change the model                                        | `tests/e2e/`        |
| Mutation   | Mull on changed code in CI; all of `model`/`engine` locally with `scripts/mutation.sh`                                             | CI, `scripts/`      |

- Golden WAVs live in `tests/e2e/golden/` and are regenerated only by a dedicated script, never by a test run.
- No pixel or screenshot tests, and no real audio hardware in automated tests.
- Coverage and mutation thresholds are measured on Linux; Windows runs the full suite without gates and runs mutation tests through WSL (`scripts/mutation.sh`).

## CI

GitHub Actions on pull requests to `main` and pushes to `main` (`.github/workflows/ci.yml`, [ADR-0012](adr/0012-ci-workflow.md)). All jobs are required checks.

| Job          | Runner          | Does                                                                     |
| ------------ | --------------- | ------------------------------------------------------------------------ |
| `conventions`| Ubuntu          | Branch, commit, PR, and attribution checks (`conventions.yml`)           |
| `format-lint`| Ubuntu          | clang-format check, clang-tidy on changed files                          |
| `linux`      | Ubuntu, GCC     | `scripts/test.sh`: build, all tests (GUI under `xvfb-run`), coverage gate |
| `windows`    | Windows, MSVC   | `windows-ci` preset (Ninja): build, all tests including GUI              |
| `mutation`   | Ubuntu, Clang   | Mull on changed lines of `model`/`engine` and `app`, one run per test executable, score ≥ 80% in each (pull requests only) |

To save Actions minutes on the private repository: ccache/sccache, cached JUCE download, `concurrency` cancelling superseded runs, and a path filter skipping the build jobs on docs-only changes (skipped jobs count as passed). If minutes still run out, `windows` runs only on pull requests.
