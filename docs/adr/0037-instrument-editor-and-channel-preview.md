# ADR-0037: Instrument editor and channel preview

- **Status:** Accepted
- **Date:** 2026-11-23
- **Issue:** #43

## Context

Every channel already has an instrument type and the parameters of both instruments in the model ([ADR-0020](0020-channel-instruments-and-naming.md)), but the GUI cannot change them: the rack only shows the `SMP` / `SYN` tag ([ADR-0029](0029-channel-rack-step-grid.md)). #43 asks for an editor that opens from that tag, with a sampler view (file, format, Load sample, waveform, gain) and a synth view (waveform, envelope, cutoff, resonance, gain, note), a switch between the two, and **Preview**, which plays the channel once through `Engine::previewChannel`. The contract fixes `InstrumentEditor(ProjectDocument&, int channelIndex, Transport& preview)`, but `Transport` ([ADR-0019](0019-transport-interface-for-the-gui.md)) has no preview. The engine only renders while it plays: a stopped `render()` clears the buffer and returns ([ADR-0023](0023-instrument-interface.md)), and a test pins that. The sample is loaded by `SampleManager` ([ADR-0031](0031-default-project-and-sample-loading.md)) and the editor does not see the loaded buffer. Pitch is out of scope, and the synth has no instrument yet, so `createInstrument` returns `nullptr` for it.

## Decision

- **Preview in the engine.** `Engine::previewChannel(int)` sets the channel's bit in an atomic `previewRequests` mask; it is lock-free and ignores an invalid index. The audio thread takes the mask at the start of each block, after a pending stop, so a preview asked for right after `stop()` still plays. For each requested channel that the project has and that has an instrument, it closes the channel's open gate, then sends `noteOn` and opens a gate that lasts one step at the project tempo (`StepClock::stepLength(tempo)`, rounded up to whole samples).
- **Preview while stopped.** A previewed channel is marked `previewing` until the next `stop()`. While stopped, `render()` updates, renders and mixes only these channels. Their gates close with `noteOff` on the exact sample one step after `noteOn`, and the instrument keeps rendering, so a one-shot sample plays to its end. Without a preview a stopped engine does exactly what it did before: it calls nothing and leaves the buffer cleared.
- **Preview while playing.** The preview opens the channel's gate like a step would, so the next step boundary closes it: the gate lasts at most one step, and the pattern goes on unchanged. `isPlaying()` and `playheadStep()` do not change.
- **Preview through the mixer.** A preview goes through the channel's mixer track like playback does, so volume, pan, mute, solo and the master apply. A muted channel therefore previews silently.
- **Preview in the GUI.** `Transport` gets `previewChannel(int)`. `EngineTransport` forwards it to the engine, and `FakeTransport` records it. This adds one method to the interface outside the issue's contract; no issue is blocked by #43.
- **The editor.** `InstrumentEditor` listens to the document. It shows a header with the channel name, two buttons `Sampler | Synth` that write `Channel::setInstrument`, and the mockup's one-line description. Below it is either `SamplerEditor` or `SynthEditor`, and the editor resizes itself for that view (920 × 500 or 920 × 600). Every control writes through `ProjectDocument::modify`. A refresh from the model writes nothing back. A channel the project no longer has is ignored.
- **Parameter controls.** Every slider sits in a `ParameterCard` (name, value, range ends). The ranges are those of `clamped(SynthParams)`: decay and release go to 5 s although the mockup says 2 s. The cutoff slider is logarithmic. Double-click resets a value to the `SynthParams` default, or 0 dB for the gain. Values are written by `beatrix/gui/ValueText.h`, which now also holds the mixer's `decibelText`.
- **File info and waveform.** `SamplerEditor` reads the file itself with `readSampleOverview`: format, length and 120 peak bars. It reads on the message thread whenever the path changes, which suits the short one-shots a drum sampler plays. It goes through an injected `StreamOpener`, like `SampleLoader`. **Load sample** only writes `SamplerParams::samplePath`; `SampleManager` still loads the audio. The file chooser is injected as a `SampleChooser`, by default an async `juce::FileChooser` for WAV, AIFF and FLAC. A choice that arrives after the editor is gone is dropped.
- **Windows.** `InstrumentEditorWindows`, owned by `MainComponent`, keeps one non-modal window per channel, titled with the channel name. `ChannelRack::setInstrumentTagHandler` reports a tag click, and `MainComponent` opens that channel's window. Opening it again brings it to the front. The close button hides the window. A window whose channel is gone is destroyed.

## Alternatives Considered

- **Let a stopped engine render every channel** — simpler, but Stop would no longer silence the tails of one-shot samples, and every stopped block would cost a full render.
- **Preview with `noteOn` only** — no gate to track, but a synth with sustain would hang until the next Play or Stop.
- **Give the editor the loaded buffer from `AudioHost`** — no second read of the file, but it changes the contract and shows the device sample rate instead of the file's.
- **One modal dialog like Audio settings, or a panel inside the main window** — a modal dialog blocks the rack while editing, and a panel needs a new layout for the main window. The mockups show the editors as windows of their own.
- **Destroy a window on close** — deleting a window from its own close button is unsafe in JUCE; hiding it is enough and keeps its position.

## Consequences

- A channel can be heard and edited without starting the pattern, and the engine's stopped path stays as cheap and as silent as before when nothing is previewed.
- Synth channels preview silently and their sound does not change until the synth instrument arrives (#41, #42). The editor already writes every synth parameter.
- A long sample file is read in full on the message thread to draw its waveform; a background read would be needed if long files become common.
- The default file chooser and the default file opener for relative paths are not covered by tests: the chooser opens a native dialog, and the app only uses absolute paths.
- Mutation testing scores the new GUI lines, so the editors share `applyLabelStyle`, `setComponentIds` and `paintPanel`, and the geometry lives in pure functions (`peakBars`, `waveformPoints`, `mapToArea`, `pathThrough`) that unit tests pin. Where a call would build a temporary object with a destructor (a `juce::String`, a `juce::Font`, a `std::function` from a lambda), the code names it first: Mull reports the removal of that temporary's destruction as a mutant of the call, which no test can kill, so a named object keeps the survivor count honest.
- #47 renders offline through the same engine. A WAV export never calls `previewChannel`, so the stopped path it relies on is unchanged.
