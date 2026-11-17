# ADR-0033: Audio settings in user settings

- **Status:** Accepted
- **Date:** 2026-11-17
- **Issue:** #36

## Context

The app opened the default output with `initialiseWithDefaultDevices(0, 2)` ([ADR-0028](0028-audio-host.md)), so the user could not pick another device, sample rate or buffer size, and nothing was remembered between starts. The device belongs to the machine, not to the song: a `.btx` project opened on another computer must not ask for a sound card that is not there. The GUI tests must not open real audio hardware.

## Decision

- We will add `AudioSettingsStore` in `beatrix_gui`. `save` writes `juce::AudioDeviceManager::createStateXml()` to the `audioDeviceState` key of a `juce::PropertiesFile`; `restore` calls `initialise(0, 2, storedState, true)`, so the first start, or a stored device that is gone, falls back to the default output.
- `showAudioSettingsDialog` opens a modal `juce::DialogWindow` titled "Audio settings" with a `juce::AudioDeviceSelectorComponent` (no inputs, one or two outputs, sample rate and buffer size). The dialog listens to the device manager and saves on every change while it is open, so there is no OK button to forget.
- `TransportBar` gets an "Audio settings" button on its right edge that calls a handler set with `setAudioSettingsHandler`. `MainWindow` in `Main.cpp` owns the user settings file (`Beatrix/Beatrix.settings` in the user's application data folder) and the store, restores the device on start and sets the handler. Its destructor deletes an open dialog before the device manager and the store go.
- On Windows the first device type, WASAPI shared mode ("Windows Audio"), is the default. ASIO stays off (`BEATRIX_WITH_ASIO` defaults to off in `cmake/JuceModules.cmake`).
- GUI tests use `FakeAudioDeviceType`, a device type with two fake outputs, added to the device manager before its first scan. On Linux `GuiTestMain` creates the window manager atoms (`WM_PROTOCOLS`, `_NET_WM_STATE`, ...) that JUCE only looks up, so that a dialog can go on the desktop under a bare `xvfb-run`. Without them X aborts the run.

## Alternatives Considered

- **Store the device in the project** — the project would carry one machine's sound card to every other machine; the issue requires user settings.
- **Save only when the dialog closes** — one write instead of several, but closing the app with the dialog open would lose the choice.
- **`MainComponent` owns the settings file** — it would read and write the real user settings in every layout test; a handler on the transport bar keeps the file in `Main.cpp`.
- **Run a window manager in CI for the dialog tests** — more moving parts in CI and in local `xvfb-run` than creating a few atoms in the test main.

## Consequences

- The chosen output, rate and buffer size survive a restart; projects stay machine-independent.
- Samples are still loaded at the rate of the first device start; a rate change in the dialog does not reload them yet.
- `beatrix_gui_tests` links X11 on Linux.
