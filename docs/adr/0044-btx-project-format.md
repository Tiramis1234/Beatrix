# ADR-0044: The .btx project format and saving

- **Status:** Accepted
- **Date:** 2026-12-07
- **Issue:** #45

## Context

A user must be able to save their work and open it later (#46). The file format is a contract: once projects exist on disk, every later version of Beatrix has to read them, so mistakes are expensive. [docs/architecture.md](../architecture.md#project-file-btx) already settled on versioned JSON through `juce::JSON`, with relative sample paths and no GUI state. This ADR fixes the schema and how the app saves. Three issues build on it: #46 (loading, round trip through `Project::operator==`), #111 (the file name label) and #116 (asking to save unsaved changes).

## Decision

- We will write a project as UTF-8 JSON with `saveProjectJson(project, projectFile)` in `model` (`beatrix/model/ProjectFile.h`). It is a pure function that returns the text and touches no file, so its unit tests need no filesystem.
- **Schema, version 1** (`projectFormatVersion = 1`). The keys are the C++ field names. The array order is the channel order:

  ```json
  {
    "formatVersion": 1,
    "tempo": 120.0,
    "master": { "volumeDb": 0.0, "pan": 0.0, "mute": false, "solo": false },
    "channels": [
      {
        "name": "Kick",
        "instrument": "sampler",
        "steps": [true, false, false, false, true, false, false, false,
                  true, false, false, false, true, false, false, false],
        "sampler": { "samplePath": "samples/kick.wav", "gainDb": 0.0 },
        "synth": { "waveform": "saw", "attackMs": 5.0, "decayMs": 200.0, "sustain": 0.7, "releaseMs": 100.0,
                   "cutoffHz": 5000.0, "resonance": 0.2, "gainDb": 0.0, "note": 48 },
        "mixer": { "volumeDb": 0.0, "pan": 0.0, "mute": false, "solo": false }
      }
    ]
  }
  ```

  - `instrument` is `"sampler"` or `"synth"`, and `waveform` is `"sine"`, `"saw"`, `"square"` or `"triangle"`. Enums are written by name, so reordering them in C++ cannot change what a file means.
  - `steps` holds exactly `stepsPerPattern` (16) booleans.
  - Both `sampler` and `synth` are written for every channel, so switching the instrument back after loading restores its settings, as it does in the app.
  - The master stores the full `MixerTrack`, so a load can compare equal with `Project::operator==`.
  - Floats are written as the `double` they convert to (`0.7F` appears as `0.699999988079071`). Reading them back as `float` gives the same value. We do not round.
- **Sample paths** are written relative to the directory of the `.btx` file, always with `/`, so a project folder can move between machines and between Windows and Linux. When there is no relative path (a sample on another drive on Windows), `juce::File::getRelativePathFrom` returns the absolute path, and we write that. An empty path stays `""`. A path that is already relative is written unchanged. The default kit has no special form: a project saved away from the build directory points at the kit with `../`.
- **No GUI state** is stored: no window positions or sizes, open editors, selection or view. The tests check the exact key set of every object.
- A reader must reject a `formatVersion` it does not know (#46). A breaking change to the schema raises the version and adds a migration from the previous one.
- **Saving in the app.** `MainComponent` keeps the current file (`projectFile()`, empty until the first save) and has:
  - `saveProject()` (Ctrl+S) writes to the current file and returns `true` when it was written. On an untitled project it starts Save As and returns `false`, because the dialog answers asynchronously. #116 treats `false` as "not saved".
  - `saveProjectAs()` (Ctrl+Shift+S) always asks for a file and replaces another or a missing extension with `.btx`. A cancelled dialog changes nothing.
  - The dialog, the writer and the error report are injected (`setProjectFileChooser`, `setProjectFileWriter`, `setSaveErrorHandler`), the same way as the Export WAV dialog (#47), so the GUI tests use fakes. Without them Save does nothing.
  - `Main.cpp` provides the real ones:
    - The dialog is `juce::FileChooser::launchAsync` with `*.btx` and an overwrite warning. It suggests the current file, or `Documents/untitled.btx` the first time.
    - The writer goes through `juce::TemporaryFile`, so a failed save leaves the old file intact, and it writes `\n` line endings on every platform.
    - Errors show an `AlertWindow` ("Cannot save <path>").
  - After a failed write, the current file and the label keep their previous values.
  - `TransportBar::setProjectFileName` shows the file name, or `untitled.btx`, in the label with the component ID `projectFileName`, as #111's contract says. #111 adds the full-path tooltip and the mockup styling.
- **Shortcuts.** `MainComponent::keyPressed` handles them with `commandModifier` (Ctrl on Windows and Linux, Cmd on macOS), and there is no `ApplicationCommandManager` because the app has no menu. `MainComponent` wants keyboard focus and takes it when the window opens. Children that do not use a key pass it up to it.

## Alternatives Considered

- **`juce::ValueTree` / XML** — it ships with JUCE and has built-in undo, but it would put JUCE types into the model's persistence. The XML is also noisier to read and to diff than JSON, and [architecture.md](../architecture.md) already chose JSON.
- **Enums as numbers** — shorter, but a reordered enum would silently change old files.
- **Steps as a list of active indices or a string such as `"x---x---"`** — more compact, but the pattern length becomes implicit and needs its own parsing. 16 booleans are explicit and trivial to validate.
- **Absolute sample paths** — simpler, but a project could not move to another folder or machine.
- **A `kit:` prefix for the bundled samples** — would avoid long `../` paths to the build directory, but it adds a second kind of path for #46 to resolve. It is left until there is an installer.
- **A synchronous `FileChooser::browseForFileToSave` so that Save on an untitled project returns the result** — needs modal loops, which JUCE discourages and the project has turned off (`JUCE_MODAL_LOOPS_PERMITTED`).
- **`ApplicationCommandManager` for the shortcuts** — needed for menus and rebindable keys, which the app does not have. It can replace `keyPressed` if a menu arrives.

## Consequences

- #46 can load what this writes and test the round trip with `Project::operator==`. It must turn `/` back into a path relative to the project file's directory.
- The shortcuts do not work while focus is in a separate instrument editor window or a text editor that consumes keys (the tempo field while typing). This is accepted for the MVP.
- There is no unsaved-changes indicator or prompt yet (#116), and no Open (#46).
- Changing a key name or the meaning of a value now requires `formatVersion` 2 and a migration.
