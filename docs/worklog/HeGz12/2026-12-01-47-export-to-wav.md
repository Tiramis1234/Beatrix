# feat(engine): export to wav

- **Date:** 2026-12-01
- **Author:** @HeGz12
- **Issue:** #47
- **PR:** #146

## What was done

- Added `WavExporter` to the engine. It renders a project offline through its own `Engine`, the same path as playback, and writes 24-bit PCM stereo WAV at 44.1 or 48 kHz.
- The file holds N loops (4 by default), ending on the exact sample where the next loop would start, then a tail. The tail keeps blocks of 512 samples while they reach −90 dBFS, up to 5 s.
- Progress is reported after every block. A cancel or a write error stops the export at once.
- **Export WAV** in the transport bar opens a dialog with the rate, the loops, a progress bar and Cancel. The export runs on a `WavExportJob` thread, so the GUI never blocks.
- The job loads the samples at the export rate. It writes a temporary file and moves it over the target only on success, so a cancelled export keeps the old file. A sample that does not load leaves its channel silent, and the dialog names it.
- Recorded the decision in ADR-0043.

## Interesting code

`src/engine/src/WavExporter.cpp` — the tail. Instead of stopping the engine, which would cut the sound, the exporter publishes the same project with every step off, so the notes that are playing ring out and no new one starts.

```cpp
// The tail: the next loop starts silent, and blocks are kept until one is below -90 dB or 5 s have passed.
engine.setProject(withoutSteps(project));
for (std::int64_t position = end; position < tailEnd; position += blockSize)
{
    const auto samplesInBlock = static_cast<int>(std::min<std::int64_t>(blockSize, tailEnd - position));
    engine.render(buffer, samplesInBlock);
    if (buffer.getMagnitude(0, samplesInBlock) < silenceThreshold)
    {
        break;
    }
    if (!keep(position, samplesInBlock))
    {
        return false;
    }
}
return onProgress(1.0F);
```

## Notes

JUCE's WAV writer deletes the stream it is given, but `WavExporter::run` only borrows the caller's stream. A small forwarding stream that passes on `write`, `setPosition` and `getPosition` solves that, because the header is rewritten when the file is closed. The Cancel test makes the sample loader wait for an event until Cancel has been pressed, so the export cannot finish first.

The first GUI mutation run scored 71%. Two causes stood out:

- **A Mull limitation.** Mutants that remove a call taking a temporary `juce::String` or `std::function`, such as `setComponentID("export")`, survived although the tests fail without that call. The same pattern shows in earlier runs on `main`. Passing named strings and a stored callback instead made them testable.
- **Redundant code.** A redundant `progress_ = 1.0F` hid a mutant of the line that really sets the progress, and an unused `written = false` could not be observed. Both were removed.
