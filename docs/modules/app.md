# Module: `app`

- **CMake targets:** `gui` (static library, output name `beatrix_gui`, alias `beatrix::gui`) and `app` (executable `Beatrix`), both in `src/app/CMakeLists.txt`
- **Namespace / include path:** `beatrix`, `beatrix/gui/...`

## Purpose

The JUCE GUI: main window layout, look and feel, the transport bar, the channel rack, the mixer, the audio device host and its settings dialog, background sample loading, and the application entry point. It is a thin layer without business logic ([ADR-0011](../adr/0011-gui-library-and-gui-tests.md)). All components live in `beatrix_gui` so GUI tests can link them; the executable holds only `src/app/Main.cpp`.

## Public API

| Type / function                 | Header                                              | Does                                                                                                   |
| ------------------------------- | --------------------------------------------------- | ------------------------------------------------------------------------------------------------------ |
| `beatrix::MainComponent`        | `src/app/include/beatrix/gui/MainComponent.h`       | Owns the `ProjectDocument`, `AudioHost`, a file-reading `SampleLoader`, `SampleManager`, `EngineTransport` and `LevelMonitor`; lays out transport bar, channel rack and mixer top to bottom; exposes `document()`, `audioHost()`, `sampleManager()`, `levelMonitor()`, the areas and `boundsConstrainer()` |
| `beatrix::AudioHost`            | `src/app/include/beatrix/gui/AudioHost.h`           | `AudioHost(ProjectDocument&)`: owns the engine and device manager; the callback renders the engine; `deviceManager()`, `engine()`, `sampleRate()`, `setSample(channel, buffer)`, `setSampleRateChangeHandler(handler)`, `dispatchPendingMessages()` |
| `beatrix::AudioSettingsStore`   | `src/app/include/beatrix/gui/AudioSettings.h`       | `AudioSettingsStore(juce::PropertiesFile&)`: `save(deviceManager)` stores the device setup, `restore(deviceManager)` opens the stored output or the default one |
| `beatrix::showAudioSettingsDialog` | `src/app/include/beatrix/gui/AudioSettings.h`    | `showAudioSettingsDialog(deviceManager, store)`: modal "Audio settings" dialog with output device, sample rate and buffer size; saves every change to the store |
| `beatrix::SampleManager`        | `src/app/include/beatrix/gui/SampleManager.h`       | `SampleManager(ProjectDocument&, AudioHost&, SampleLoader&)`: loads a channel's sample in the background whenever its `samplePath` changes; `setLoadErrorHandler(handler)`, `finishPendingLoads()`, `reloadAll()` |
| `beatrix::EngineTransport`      | `src/app/include/beatrix/gui/EngineTransport.h`     | `EngineTransport(Engine&)`: `Transport` over the engine (`play`/`stop`/`isPlaying`/`playheadStep`/`previewChannel`) |
| `beatrix::Transport`            | `src/app/include/beatrix/gui/Transport.h`           | Interface the GUI controls playback through: `play()`, `stop()`, `isPlaying()`, `playheadStep()` (−1 when stopped), `previewChannel(channelIndex)` |
| `beatrix::InstrumentEditor`     | `src/app/include/beatrix/gui/InstrumentEditor.h`    | `InstrumentEditor(ProjectDocument&, channelIndex, Transport& preview)`: the channel's name, a **SAMPLER** / **SYNTH** switch and the matching view; `samplerEditor()`, `synthEditor()`, `samplerButton()`, `synthButton()`, `nameLabel()`, `channelIndex()` |
| `beatrix::SamplerEditor`        | `src/app/include/beatrix/gui/SamplerEditor.h`       | `SamplerEditor(ProjectDocument&, channelIndex, Transport&, StreamOpener)`: sample path and format, **Load sample**, **Preview**, waveform, gain; `setFileChooser(chooser)` replaces the system file dialog |
| `beatrix::SynthEditor`          | `src/app/include/beatrix/gui/SynthEditor.h`         | `SynthEditor(ProjectDocument&, channelIndex, Transport&)`: waveform buttons, note **−** / **+**, **Preview**, waveform and amp envelope drawings, attack, decay, sustain, release, cutoff, resonance, gain; `card(Parameter)`; `waveformPoints(waveform, area)` and `envelopePoints(synth, area)` give the drawings |
| `beatrix::SampleOverview`       | `src/app/include/beatrix/gui/SampleOverview.h`      | `SampleOverview(StreamOpener)`: `setPath(path)` reads the file at its own rate; `info()` (`44.1 kHz · mono · 0.42 s`), `peaks()` (128 parts), `lengthSeconds()`; draws the bars and a time axis |
| `beatrix::ParameterCard`        | `src/app/include/beatrix/gui/ParameterCard.h`       | Name and formatted value above a horizontal slider, with the range ends below; `setValue(value)` shows a model value, the handler set with `setChangeHandler` gets the user's |
| `beatrix::channelAt`, `beatrix::modifyChannel` | `src/app/include/beatrix/gui/ChannelEdit.h` | The channel at an index or null, and a change to it through the document that does nothing once the channel is gone; the editors use them because they keep their index while channels are removed |
| `beatrix::editorText::*`        | `src/app/include/beatrix/gui/EditorText.h`          | Value texts: `gain`, `duration`, `frequency`, `percent`, `decimal`, `noteName`, `sampleInfo` |
| `beatrix::TransportBar`         | `src/app/include/beatrix/gui/TransportBar.h`        | `TransportBar(ProjectDocument&, Transport&)`: Stop, Play, step counter, tempo controls, the pink master level meter with its clip lamp, Audio settings and Export WAV; `setAudioSettingsHandler(handler)`, `setExportHandler(handler)`, `setLevelMonitor(monitor)`, `masterMeter()` |
| `beatrix::ExportWavPanel`       | `src/app/include/beatrix/gui/ExportWavPanel.h`      | `ExportWavPanel(ProjectDocument&, const SampleLoader&, FileChooser)`: the Export WAV dialog's sample rate (44.1 or 48 kHz) and loops (1–16, default 4), **Export**, which asks the `FileChooser` for the file and starts a `WavExportJob`, a progress bar, **Cancel** and the result; `settings()`, `progress()` |
| `beatrix::WavExportJob`         | `src/app/include/beatrix/gui/WavExportJob.h`        | `WavExportJob(project, settings, loader, target)`: exports on its own thread; loads the samples at the export rate, writes a temporary file and moves it to the target on success; `start()`, `cancel()`, `status()` (running, succeeded, cancelled, failed), `progress()`, `silentChannels()` |
| `beatrix::ChannelRack`          | `src/app/include/beatrix/gui/ChannelRack.h`         | `ChannelRack(ProjectDocument&, Transport&)`: one row per channel and 16 step cells, the playing column highlighted; `stepCell(channel, step)`, `instrumentTag(channel)`, `channelName(channel)`, `highlightedStep()` (−1 when nothing is highlighted), `setInstrumentTagHandler(handler)`, `addChannelButton()`, `removeChannel(channel)`, `channelMenu(channel)` |
| `beatrix::StepCell`             | `src/app/include/beatrix/gui/StepCell.h`            | One step of one channel: a toggle `juce::Button` that shows whether the step is on and whether it is in the playing column, has a unique accessible title and takes no keyboard focus; `setStepOn()`, `isStepOn()`, `setPlayhead()`, `isPlayhead()` |
| `beatrix::MixerView`            | `src/app/include/beatrix/gui/MixerView.h`           | `MixerView(ProjectDocument&)`: the `Mixer` title and one `MixerStrip` per channel plus the master; `stripCount()`, `strip(index)` (master last), `title()`, `setLevelMonitor(monitor)` |
| `beatrix::MixerStrip`           | `src/app/include/beatrix/gui/MixerStrip.h`          | `MixerStrip(ProjectDocument&, channelIndex or masterIndex)`: name, pan, M, S, level meter and volume fader; `volumeFader()`, `panControl()`, `muteButton()`, `soloButton()`, `levelMeter()` |
| `beatrix::LevelMeter`           | `src/app/include/beatrix/gui/LevelMeter.h`          | `LevelMeter(Orientation, barColour)`: two bars on a −60 to 0 dBFS scale; `setPeak(StereoPeak)`, `level(channel)`, `barBounds(channel)`; `showClipIndicator(bool)`, `setClipped(bool)`, `clipped()`, `setClipResetHandler(handler)` |
| `beatrix::LevelMonitor`, `beatrix::Levels` | `src/app/include/beatrix/gui/LevelMonitor.h` | `LevelMonitor(Engine&)`: the only reader of the engine's peaks; polls at 30 Hz and gives one `Levels` (peak of every track and of the master, `masterClipped`) to every `LevelMonitor::Listener`; `poll()`, `resetMasterClip()` |
| `beatrix::BeatrixLookAndFeel`   | `src/app/include/beatrix/gui/BeatrixLookAndFeel.h`  | Mockup colours and embedded fonts for every JUCE component                                             |
| `beatrix::colours::*`           | `src/app/include/beatrix/gui/BeatrixLookAndFeel.h`  | Palette: `graphite`, `panel`, `line`, `cream`, `muted`, `accent`, `accentPlaying`, `linePlaying`       |

`MixerView` and `MixerStrip` ([ADR-0027](../adr/0027-mixer-strips-in-the-gui.md), mockup: [mixer](../ui/README.md#mixer)):

- The `Mixer` title (component ID `mixerTitle`, UI font, bold, cream) sits in a 36 px row at the top left; the strips fill the area below it.
- The strips sit side by side in channel order with the master last; they are rebuilt when the channel count changes.
- The fader goes from −60 dB (shown as `-∞ dB`) to +6 dB and shows its value in dB; the pan control goes from −1 to +1; double-clicking either resets it to 0.
- Fader, pan, **M** and **S** write through `ProjectDocument::modify` (`Channel::setMixer`, `Project::setMaster`). `MixerView` listens to the document and refreshes the controls without writing back.
- The master strip shows only its name and fader; its pan, mute and solo are hidden because nothing reads them in the MVP ([ADR-0021](../adr/0021-mixer-track-state.md)).
- The strips change the model only; the engine applies the volume (#37), pan (#38), mute and solo (#39).
- Every strip has a `LevelMeter` between the buttons and the fader, in the channel strips cream and in the master pink. `MixerView` is a `LevelMonitor::Listener` (after `setLevelMonitor`): strip *n* shows the peak of channel *n*, the master strip the master peak. Only the master meter has the clip lamp; clicking it resets the clip through the monitor.

`LevelMeter` and `LevelMonitor` ([ADR-0040](../adr/0040-peak-meters-and-clip-indicator.md), mockup: [mixer](../ui/README.md#mixer), [transport bar](../ui/README.md#transport-bar)):

- `Engine::trackPeak` and `masterPeak` reset the peak they return, so only `LevelMonitor` reads them: every 33 ms it reads each track and the master once and passes the same `Levels` to the mixer and the transport bar, which both show the master.
- A `LevelMeter` rises to the peak it is given and otherwise falls 1 dB per poll (about 30 dB/s), on a scale from −60 dBFS (empty) to 0 dBFS (full). It is vertical (left, right) in a strip and horizontal (left above right) in the transport bar, next to the `MASTER` caption.
- The clip lamp sits above the bars of the Master strip and right of the transport meter, with the component ID `clip`. It is pink while the master has gone above 0 dBFS, whatever happens afterwards, and a click turns it off and resets the clip in the engine; both lamps follow the engine state. There is no limiter on the master.
- The meters have no "L" and "R" captions and no peak hold.

`ChannelRack` and `StepCell` ([ADR-0029](../adr/0029-channel-rack-step-grid.md), [ADR-0032](../adr/0032-playhead-highlight-in-the-channel-rack.md), mockup: [channel rack](../ui/README.md#channel-rack)):

- One row per channel with the channel number, its name and the `SMP` / `SYN` instrument tag, plus 16 step cells.
- The step numbers 1–16 sit in the header; every fourth (1, 5, 9, 13) is bold and `colours::cream`, the rest plain and `colours::muted`.
- Inactive cells alternate in groups of four between `colours::line` (steps 1–4 and 9–12) and `colours::panel` (5–8 and 13–16); an active step is `colours::accent`. A hovered or pressed cell is 10% brighter.
- While the transport runs, the playing column is highlighted as a whole: an active step is `colours::accentPlaying` and an inactive one `colours::linePlaying`, whatever its group of four; hover and press still brighten that colour. The rest of the grid keeps its colours. A 30 Hz timer polls `Transport::playheadStep()`, so the column follows the audio within one frame and disappears on stop; a playhead outside 0–15 (`-1` when stopped) highlights nothing. Only the cells of the column the playhead left and of the one it entered repaint.
- A click toggles the step through `ProjectDocument::modify` and `Pattern::toggleStep`. The cell only shows the model; `ChannelRack` listens to the document, refreshes the rows and rebuilds them when the channel count changes.
- The grid fills the width: 20 px side padding, a 250 px label column, a 44 px header with the numbers, a 28 px footer for the Add channel button, 4 px between cells and 10 px before every fourth step. The columns share the width left for the cells, so their widths differ by at most one pixel and the last cell ends 20 px from the right edge; the step numbers use the same column positions. The row height follows from the rack height, so the grid also fits a resized window.
- A double-click on a channel name edits it in place; Enter or losing focus confirms and Escape discards. The name is written through `ProjectDocument::modify` and `Channel::setName`, which trims it; an empty or blank name is rejected and the label shows the old name again. The mixer strip shows the new name through `MixerView`. While the name is being edited, project changes from elsewhere leave the editor open ([ADR-0036](../adr/0036-renaming-channels-in-the-rack.md)).
- A click on the `SMP` / `SYN` tag calls the handler set with `setInstrumentTagHandler` with the channel; `MainComponent` opens that channel's instrument editor.
- The **+ Add channel** button (component ID `addChannel`) sits under the last row, at the left of the label column. It writes `Project::addChannel`, so the new channel is an empty sampler named with the lowest free `Channel N`, and it is disabled while the project has `Project::maxChannels` (8) channels. The rack keeps a 28 px footer for it at every channel count ([ADR-0041](../adr/0041-add-and-remove-channels-in-the-rack.md)).
- A right click on a channel name opens a menu with **Remove channel**, which calls `removeChannel(channel)` and so `Project::removeChannel`: the channels after it move up, the mixer loses a strip and the engine and the sample loading follow the model. The item is disabled for the last channel left, and `removeChannel` ignores an invalid index and the last channel. `channelMenu(channel)` builds the menu for the GUI tests; a menu that outlives the rack does nothing.
- `stepCell(channel, step)`, `instrumentTag(channel)`, `channelName(channel)` and `highlightedStep()` expose the pieces for the GUI tests. The step-number and row-number labels have the component IDs `stepNumber0`–`stepNumber15` and `channelNumber0`–`channelNumber7`.

`InstrumentEditor`, `SamplerEditor` and `SynthEditor` ([ADR-0037](../adr/0037-instrument-editor-and-channel-preview.md), mockups: `docs/ui/sampler-editor.png`, `docs/ui/synth-editor.png`):

- `MainComponent` opens one window (920 × 680) per channel, titled with the channel's name, when its tag is clicked; clicking again brings the open window to the front, and closing it destroys the editor. `instrumentEditorWindow(channel)` returns the open window or null.
- The header shows the channel's name, the **SAMPLER** / **SYNTH** switch and a hint on how the instrument plays. The switch writes `Channel::setInstrument`; the settings of the other instrument stay in the model.
- Every control writes through `ProjectDocument::modify` (`Channel::setSampler`, `Channel::setSynth`); the editors listen to the document and show changes made elsewhere without writing back. An editor whose channel was removed ignores its controls.
- Sampler: **Load sample** opens the system file dialog (WAV, AIFF, FLAC) and writes only `samplePath`; `SampleManager` loads the file for the engine. `SampleOverview` reads the file itself, at its own sample rate, for the format line and the waveform; an empty path shows `No sample loaded` and an unreadable file `Cannot read the file`. Gain goes from −60 dB (`-∞`) to +6 dB.
- Synth: Sine, Saw, Square and Triangle select the waveform; **−** / **+** change the note by a semitone within 0–127, shown as a name (48 is `C3`, middle C is `C4`); attack 0–2 s, decay and release 0–5 s (skewed around 500 ms), sustain 0–100 %, cutoff 20 Hz–20 kHz (skewed around 1 kHz), resonance 0–1, gain as above. The drawings show the selected waveform and the shape of the amp envelope.
- **Preview** calls `Transport::previewChannel(channel)`, which plays the channel once through the engine without starting the pattern.

Layout rules in `MainComponent` (from the [UI mockup](../ui/README.md#main-window)):

- the transport bar is `transportBarHeight` (72 px) tall;
- the channel rack and the mixer share the rest of the height at 450:380;
- the window cannot be smaller than `minimumWidth` × `minimumHeight` (1024 × 640).

`BeatrixLookAndFeel` loads Space Grotesk (UI) and JetBrains Mono (monospaced) from binary data built from `assets/fonts/` ([ADR-0013](../adr/0013-embedded-fonts-and-look-and-feel.md)). JUCE's default sans-serif and monospaced placeholder names also resolve to these faces, so the UI never depends on fonts installed on the machine.

`TransportBar` (mockup: [transport bar](../ui/README.md#transport-bar), [ADR-0019](../adr/0019-transport-interface-for-the-gui.md)):

- **Play** calls `Transport::play()`; the button is pink (`colours::accent`) while `isPlaying()`.
- **Stop** calls `Transport::stop()`; the counter returns to `01 / 16`.
- The step counter shows `playheadStep() + 1` as `NN / 16` (`01` when stopped). A 30 Hz timer polls the transport and refreshes the counter, Play and the tempo field.
- **−** / **+** change the tempo by 0.1 BPM; double-clicking the tempo field lets you type one. Both go through `ProjectDocument::modify`; `Project::setTempo` clamps to 40–300 BPM and rounds to 0.1 BPM. Text that is not a number is discarded.
- **Audio settings** on the right edge calls the handler set with `setAudioSettingsHandler`; without one it does nothing. `MainWindow` sets it to open the audio settings dialog.
- The controls have the component IDs `play`, `stop`, `stepCounter`, `tempo`, `tempoDown`, `tempoUp`, `audioSettings`, `masterMeter` and `masterCaption`, which the GUI tests use.

Audio settings ([ADR-0033](../adr/0033-audio-settings-in-user-settings.md)):

- The device setup lives in the user settings (`juce::PropertiesFile`, key `audioDeviceState`), never in the project. `MainWindow` keeps them in `Beatrix/Beatrix.settings` in the user's application data folder (`~/.config` on Linux, `%APPDATA%` on Windows).
- `restore` opens the stored output (stereo, no inputs) or, when nothing is stored or the stored device is gone, the default one. On Windows that is WASAPI shared mode; ASIO is off.
- The dialog (`juce::AudioDeviceSelectorComponent`) saves after every change while it is open. `MainWindow` deletes an open dialog before the device manager goes.

`AudioHost` ([ADR-0028](../adr/0028-audio-host.md)):

- The constructor does not open a device, so GUI tests stay headless. They drive `audioDeviceAboutToStart` and the callback with `tests/gui/support/FakeAudioDevice.h`.
- `audioDeviceAboutToStart` calls `Engine::prepare` with the device sample rate and block size and sizes a stereo output buffer. A later `aboutToStart` (device restart) prepares again.
- When `aboutToStart` sees a different sample rate than the last one, it posts the change to the message thread (`juce::AsyncUpdater`, because the device may start on another thread), which calls the handler set with `setSampleRateChangeHandler(handler)` with the new rate. A restart at the same rate posts nothing; an empty handler ignores the change. `dispatchPendingMessages()` delivers a posted change at once (the GUI tests have no message loop) ([ADR-0042](../adr/0042-reload-samples-on-sample-rate-change.md)).
- The callback renders one engine block and copies it to the device channels. Extra channels are cleared; a null channel pointer is skipped.
- Every channel gets `createInstrument` at construction. A type change rebuilds that channel; a channel-count change rebuilds all of them; mixer edits do not.
- `setSample(channel, buffer)` keeps the buffer for the channel; a sampler channel gets a new `SamplerInstrument` that plays it, and a sampler rebuilt later gets it again. `nullptr` leaves the sampler silent; an invalid index is ignored. `sampleRate()` is the rate of the last `aboutToStart` (44.1 kHz before one).
- The device manager is destroyed first so the callback cannot run after the engine is gone.

`SampleManager` ([ADR-0031](../adr/0031-default-project-and-sample-loading.md)):

- At construction and on every document change it compares each channel's `samplePath` with the last one it saw. A new path is loaded with `SampleLoader` on a one-thread `juce::ThreadPool` at `AudioHost::sampleRate()`; an empty path, also that of a removed channel, clears the sample at once.
- Results are applied on the message thread (`juce::AsyncUpdater`), and only while the path is still the channel's. A loaded buffer goes to `AudioHost::setSample`; a failed load clears the sample and calls the handler set with `setLoadErrorHandler(channel, message)`. `MainComponent` logs it as `Cannot load the sample of channel N: <message>`.
- `finishPendingLoads()` waits for the requested loads and applies them at once (the GUI tests have no message loop). The destructor drops loads that have not started and waits for the running one.
- `reloadAll()` loads every non-empty path again at `AudioHost::sampleRate()`. The old buffers stay with the host and keep playing until the new ones are applied, so there is no silence gap and the audio thread allocates nothing; a failed reload clears the sample and is reported like a failed load. `MainComponent` calls it from the `AudioHost` sample rate change handler, so samples keep their pitch after the device or its rate changes in the audio settings dialog ([ADR-0042](../adr/0042-reload-samples-on-sample-rate-change.md)).
- A result is applied only while the device still runs at the rate it was loaded at; one loaded at an old rate is dropped, and the reload started for the new rate replaces it.

`Main.cpp` defines `beatrix::Application` and `beatrix::MainWindow`. `MainComponent` owns the document, the audio host and the engine transport. On start the application:

1. installs the look and feel as the default;
2. opens a resizable window titled `windowTitle()` and constrained by `MainComponent`;
3. restores the stored audio device with `AudioSettingsStore::restore` (the default output on the first start) and sets the transport bar's Audio settings handler;
4. replaces the document with `createDefaultProject` over the `samples/` folder next to the binary, which the build copies from `assets/samples/`, so the kit loads at the device rate.

On shutdown it releases the window first (which closes an open audio settings dialog and then the device) and the look and feel last.

**Export WAV** (#47, [ADR-0043](../adr/0043-offline-wav-export.md)) is the cream button at the right end of the transport bar. `Main.cpp` opens an "Export WAV" dialog with an `ExportWavPanel` and the system save dialog as its `FileChooser` (a name without `.wav` gets it). The panel locks the rate, loops and Export while the job runs and shows its progress; Cancel stops it. The result line reads `Exported beat.wav.`, plus `Silent, the sample did not load: Channel 2.` when a sample failed, `Export cancelled.` or `Could not write beat.wav.`. A cancelled or failed export leaves an existing file as it was. Closing the main window deletes the dialog, which cancels the export and waits for it.

## Dependencies

| Depends on                       | Why                                                        |
| -------------------------------- | ---------------------------------------------------------- |
| `beatrix::engine`, `beatrix::model` | Window title and product info; `ProjectDocument` and `stepsPerPattern` for the transport bar; `SampleLoader` and `SamplerInstrument` for the samples; `createDefaultProject` in `Main.cpp`; `WavExporter` for the export |
| `beatrix_binary_data` (private)  | Embedded font files (`juce_add_binary_data`)               |

Used by: the `app` executable and `beatrix_gui_tests`.

## Threading and real-time rules

`AudioHost::audioDeviceIOCallbackWithContext` and `Engine::render` run on the audio thread. `SampleManager` loads files on its own thread and hands the results back through a mutex-guarded queue. `WavExportJob` loads the samples and renders the export on its own thread; `ExportWavPanel` polls its atomic status and progress at 30 Hz, and its mutex-guarded list of silent channels once it has finished. Everything else in this module runs on the message thread. Per the [Real-Time Rules](../architecture.md#real-time-rules), the callback does not lock, allocate or do I/O: it renders into the buffer sized in `aboutToStart` and copies it. `TransportBar` and `ChannelRack` poll `EngineTransport` at about 30 Hz, and `LevelMonitor` reads the engine's peaks at about 30 Hz.

## Tests

| Test file                                   | Covers                                                                                              |
| ------------------------------------------- | --------------------------------------------------------------------------------------------------- |
| `tests/gui/MainComponentLayoutTests.cpp`    | Stacking order, 450:380 proportions on resize, minimum window size, embedded UI and mono fonts, bold and plain faces, unknown fonts, mockup colours |
| `tests/gui/TransportBarTests.cpp`           | Play and Stop drive the transport, Play is pink while playing, the counter follows the playhead, tempo −/+ by 0.1 BPM, typed tempo limited to 40–300 BPM, the Audio settings button calls its handler, the master meter's position, colour, peak and clip lamp, a click on the lamp, a bar that stops listening when destroyed (uses `tests/gui/support/FakeTransport.h`) |
| `tests/gui/ExportWavTests.cpp`              | The Export WAV button (position, colours, handler); the job writes the file at the export rate with samples loaded at that rate, reports channels whose sample did not load, keeps the old file when cancelled, fails on an unwritable folder; the panel's defaults, choices, layout, export with progress and result text, a closed chooser, Cancel, a failed write, a file chosen after the panel closed (files in memory from `tests/gui/support/InMemoryFiles.h`, the target in a temporary folder) |
| `tests/gui/AudioSettingsTests.cpp`          | Nothing stored uses the default device, a saved setup is restored, the button opens the dialog, dialog changes go to the user settings and not to the project, a closed dialog stops saving (uses `tests/gui/support/FakeAudioDeviceType.h`) |
| `tests/gui/MixerViewTests.cpp`              | One strip per channel plus master, strip layout and painting, fader range and dB text, fader, pan, M and S write the model, model changes (also adding and removing channels) update the controls, the level meter of every strip (position, colour, the peaks of their own channels, after a channel is removed), the master clip lamp and its reset, a view that stops listening when destroyed, the main window's meters |
| `tests/gui/LevelMeterTests.cpp`             | The decibel scale and its floor and top, decay between polls and its stop at silence, a louder peak at once, vertical and horizontal bar pixels, the bar colour, the clip lamp (hidden by default, not over the bars, its state, a click that resets it with and without a handler) |
| `tests/gui/LevelMonitorTests.cpp`           | One poll reports every track and the master, every listener gets the same peaks, only what was rendered since the last poll, a latched clip, reset at once, a removed listener, the 30 Hz timer (uses `tests/unit/support/FakeInstrument.h`) |
| `tests/gui/ChannelRackTests.cpp`            | One row per channel and 16 cells with the pinned grid geometry, the columns filling the rack width at 1024–1040, 1366 and 1920, row number, name and `SMP` / `SYN` tag and its text, bold every fourth step number, unique accessible titles and no keyboard focus, hover and press brightening, a click toggles the step and paints it pink, model changes (including channel 1 step 1) update the grid, also when a channel is removed, a rack with no room below the header keeps the cells unchanged, the playing column highlighted and following the playhead on a 30 Hz timer (`tests/gui/support/FakeTransport.h`), the highlight gone on stop, only the two changing columns repainted, the playhead read before the first tick, an out-of-range playhead highlighting nothing, the highlight surviving a channel count change, a tag click reporting its channel (also after a rebuild) |
| `tests/gui/ChannelRackChannelsTests.cpp`    | The Add channel button adds an empty sampler channel, its ID and label, disabled at eight channels and enabled again after a removal or a replaced project, under the last row at any channel count; `removeChannel` deletes that channel and moves the next ones up, keeps the last channel, ignores invalid indices; the menu offers Remove channel (disabled for the last channel, acting on the channel it was opened for, safe after the rack is gone), a right click opens it and a left click does not; the mixer follows additions and removals; the main window's rack and mixer; the sound of a channel that moved up |
| `tests/gui/InstrumentEditorTests.cpp`       | Sampler view: the channel's sample, no sample, Load sample sets the path, a cancelled choice, gain, changes made elsewhere, Preview, a removed channel, layout; synth view: shows and writes every parameter, every waveform, note limits, Preview, changes made elsewhere, a removed channel, layout and drawings; the editor: the view of the channel type, the hints, switching the type, name and type changes, a removed channel, layout, reading from the file system; exact positions, fonts, colours and pixels of every view, the waveform and envelope geometry, a file read only when its path changes, editors that stop listening when destroyed; the main window opens, sizes, brings to the front, reuses and closes editor windows from the rack tag, and Preview leaves the engine stopped |
| `tests/gui/ChannelEditTests.cpp`            | `channelAt` inside and outside the project, `modifyChannel` writes through the document and ignores a removed channel |
| `tests/gui/SampleOverviewTests.cpp`         | Format and length, peaks per part covering every frame and channel, empty path, missing, unreadable and empty files, forgetting the old sample, files shorter than the peaks, repainting, the bars, gaps and axis labels pixel by pixel (files in memory from `tests/gui/support/InMemoryFiles.h`) |
| `tests/gui/ParameterCardTests.cpp`          | Name, value and range, the user's changes reported, model values not reported, no handler, exact layout, fonts and colours, the panel and its outline |
| `tests/gui/EditorTextTests.cpp`             | Gain with `-∞`, ms and s, Hz and kHz, percent, decimals, note names, sample info |
| `tests/gui/AudioHostTests.cpp`              | Engine transport play/stop/playhead/preview, the device callback renders the engine, device restart prepares again, instrument type and channel-count rebuilds, mixer edits keep the instrument, `setSample` plays, clears and survives rebuilds, `sampleRate()` follows the device, a rate change calls the handler on the message thread, a restart at the same rate and a missing handler do nothing, Play on the main window starts the engine (uses `tests/gui/support/FakeAudioDevice.h`) |
| `tests/gui/SampleManagerTests.cpp`          | A changed path loads the sample, a failed load is silent and reported, unchanged paths are not reloaded, empty and stale paths, the initial project, removed channels; a rate change reloads every sample, the same rate reloads nothing, the old buffer plays until the reload finishes, a failed reload is reported, channels without a sample are skipped, a result loaded at an old rate is dropped; the main window plays the shipped kit, logs a failed load and reloads on a rate change |
| `tests/e2e/PlaybackRenderTests.cpp`         | Offline render of a known two-channel pattern: each in-memory sample starts at its step sample (`beatrix_e2e_tests`, CTest label `e2e`) |

GUI tests run in `beatrix_gui_tests`, whose own `main` (`tests/gui/GuiTestMain.cpp`) initialises the JUCE GUI; on headless Linux they need `xvfb-run`. On Linux the test main also creates the window manager atoms that JUCE windows need when no window manager runs, so the dialog tests can put a window on the desktop. `src/app` is excluded from the coverage gate, but the `gui` library is part of mutation testing, in its own run with `mull-gui.yml` (`beatrix_enable_mutation`, [ADR-0022](../adr/0022-mutation-testing-for-the-gui.md)); `Main.cpp` is not mutated.

## Status and open issues

Implemented: main window layout (#28), look and feel and embedded fonts (#70), GUI library and test runner (#51), play, stop and tempo controls (#31), channel rack step grid (#29), the playing step highlight (#35), mixer strips (#61), playback through the audio device (#60), the default project and background sample loading (#34), the audio settings dialog (#36), renaming channels (#44), the instrument editor with channel preview (#43), level meters and the clip lamp (#40), adding and removing channels (#117), WAV export (#47). The rack has no title or pattern label yet; the mixer has no "Mixer" title yet; the transport bar has no file name yet (#45). Play starts the engine, the drum channels play the shipped kit and the synth channels play their tone; samples are not reloaded when the device rate changes. Planned:

