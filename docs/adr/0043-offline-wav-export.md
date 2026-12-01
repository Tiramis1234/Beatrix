# ADR-0043: Offline WAV export

- **Status:** Accepted
- **Date:** 2026-12-01
- **Issue:** #47

## Context

Users want to send a rhythm to people who do not have Beatrix (#47), so the project has to become a WAV file. The export must sound like playback, stay out of the way of the audio device, and let the user cancel. #48 will compare a golden render with `WavExporter`, so the length of the file has to follow exact rules. The owner pointed out on #47 that `Engine::stop()` cuts the notes that are still sounding, so a tail cannot come from stopping the engine.

## Decision

We will render offline through the same `Engine` as playback, in a `WavExporter` in the engine module, and run it from a `WavExportJob` thread in the app.

- **Engine path.** `WavExporter` builds its own `Engine` at the export rate with blocks of 512 samples. Sampler channels get a `SamplerInstrument` with the given sample; synth channels get `createInstrument`. The mixer, pan, mute and solo apply as in playback.
- **Loops.** The loops end on the sample where step `loops × 16` starts, found with a private `StepClock`, so fractional step lengths end where playback would start the next loop. With no loops (or fewer), only the tail is written.
- **Tail.** After the last loop the exporter publishes the same project with every step off and keeps rendering, so open notes finish but none starts. The tail is rendered in blocks of 512. A block is written if its peak on either channel is at or above −90 dBFS, and the tail ends at the first block below that, which is not written. The tail is at most 5 s, cut to the exact sample.
- **File.** The file is 24-bit PCM stereo at the chosen rate: 44.1 kHz by default, or 48 kHz. JUCE's WAV writer deletes the stream it gets, so the exporter wraps the caller's stream in a forwarding stream it owns.
- **Progress and cancel.** After every written block, `onProgress` gets the rendered samples divided by the longest possible length (loops plus 5 s). The last call gets 1. If `onProgress` returns false, or a write fails, `run` returns false at once.
- **App.** **Export WAV** in the transport bar opens a dialog with the rate (44.1 or 48 kHz) and the loops (1–16, default 4). **Export** asks for the file, then a `WavExportJob` thread runs the export. The job loads the samples at the export rate with a `SampleLoader`, because the playback buffers are at the device rate. It writes a temporary file next to the target and moves it there only on success. The panel polls the job at 30 Hz for its progress and result, so every component stays on the message thread. A sample that does not load leaves its channel silent, and the dialog names it.

## Alternatives Considered

- **`stop()` after the last loop** — it cuts the tail: the engine only clears the buffer while stopped (ADR-0023).
- **A new `Engine` method for the tail** — would change the contract #57 owns; publishing a project without steps needs no change.
- **Trimming the tail to the last sample above −90 dB** — more exact, but needs a buffer of up to 5 s and gives no benefit the golden render (#48) needs; whole blocks are simple and deterministic.
- **Reusing the samples `AudioHost` plays** — they are at the device rate, which is not always the export rate, and the exporter does not resample.
- **Writing straight to the target** — a cancelled or failed export would leave a broken file in place of a good one.
- **Aborting the export when a sample does not load** — playback already keeps such a channel silent, so the export does the same and says which channels were silent.

## Consequences

- The exported file sounds like playback, and #48 can render a golden file with `WavExporter` alone.
- The tail length depends on the 512-sample blocks: a tail is a whole number of blocks, unless the 5 s cap cuts it.
- An export loads every sample again and renders on its own thread, so it takes as long as the CPU needs, not the length of the song, and never blocks the GUI or the audio device.
- Closing the main window deletes the dialog, which cancels the export and waits for its thread.
- Other formats than WAV are out of scope.
