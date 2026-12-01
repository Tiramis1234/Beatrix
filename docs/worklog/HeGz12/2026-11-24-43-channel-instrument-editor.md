# feat(app): add the channel instrument editor

- **Date:** 2026-11-24
- **Author:** @HeGz12
- **Issue:** #43
- **PR:** #130

## What was done

- Clicking a channel's `SMP` / `SYN` tag in the channel rack opens that channel's instrument editor in its own window, one window per channel.
- `InstrumentEditor` shows the channel name and a **SAMPLER** / **SYNTH** switch above one of two views:
  - **Sampler:** path and format line, **Load sample**, **Preview**, the waveform and gain.
  - **Synth:** waveform buttons, note −/+, **Preview**, drawings of the waveform and amp envelope, ADSR, cutoff, resonance and gain.
- Every control writes through `ProjectDocument::modify`.
- Added `Engine::previewChannel(int)` and `Transport::previewChannel`. They play one channel once, outside the pattern, for one step at the project tempo, also while stopped.
- Recorded the decision in ADR-0037.

## Interesting code

`src/engine/src/Engine.cpp` — the message thread asks for a preview with one atomic bit per channel, and the audio thread closes the preview's gate on the exact sample where its step ends.

```cpp
void Engine::previewChannel(int channelIndex)
{
    // ...
    previewRequests.fetch_or(std::uint32_t{1} << static_cast<unsigned>(channelIndex));
}

void Engine::renderPreview(int channel, int numSamples)
{
    // ...
    const auto gateEnd = static_cast<int>(previewGateLeft.at(index));
    instrument->render(channelBuffer, 0, gateEnd);
    instrument->noteOff();
    gateOpen.at(index) = false;
    if (gateEnd < numSamples)
    {
        instrument->render(channelBuffer, gateEnd, numSamples - gateEnd);
    }
}
```

## Notes

The first implementation (#126) was merged and then reverted in #129. The editor was rewritten from scratch on a fresh branch and merged in #130, so this entry describes #130.
