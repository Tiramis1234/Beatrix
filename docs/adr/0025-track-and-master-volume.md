# ADR-0025: Track and master volume in the engine

- **Status:** Accepted
- **Date:** 2026-11-02
- **Issue:** #37

## Context

The model keeps a `MixerTrack` per channel and one for the master ([ADR-0021](0021-mixer-track-state.md)), but `Engine::render` ([ADR-0023](0023-instrument-interface.md)) let every instrument add straight into the output buffer, so there was nowhere to apply a volume to one channel only. Pan (#38) and mute and solo (#39) have to work on the same per-channel signal, and the meters (#40) read it. A volume change must not click, and `render` must not allocate or lock ([Real-Time Rules](../architecture.md#real-time-rules)).

## Decision

- We will add `beatrix::MixerTrackProcessor` to `engine`. `prepare(sampleRate)` is called off the audio thread; `process(buffer, startSample, numSamples, track)` changes a stereo range in place and is the one call that #38 extends with pan.
- The volume is `juce::Decibels::decibelsToGain(track.volumeDb, minGainDb)`: `minGainDb` (−60 dB) is exact silence and the maximum is +6 dB, as in the model.
- The gain follows the volume through a `juce::SmoothedValue` with a 20 ms linear ramp, so a change makes no click. A linear ramp is used because a multiplicative one cannot reach 0. The first block after `prepare()` takes the volume at once, so a loaded project does not fade in.
- `Engine` owns one `MixerTrackProcessor` and one stereo buffer per channel, plus a processor for the master. `prepare()` sizes the buffers for the maximum block size (the constructor does the same for the documented defaults), so `render()` allocates nothing.
- `Engine::render` clears the used part of the buffer of every channel that has an instrument, lets the instruments render into their own buffers (segment by segment, as before), applies each channel's processor, adds the channels to the output and applies the master processor to the sum last. The track settings are read from the project of the snapshot the block renders with ([ADR-0024](0024-realtime-snapshot-handoff.md)), so they need no extra handoff.

## Alternatives Considered

- **Instruments multiply their own output** — it would repeat the gain and smoothing code in the sampler and the synth, and pan and mute would need it again.
- **Apply the channel volume to the shared output buffer after each instrument** — the channels cannot be separated once they are summed, and the meters (#40) and pan need the signal of one channel.
- **A multiplicative `SmoothedValue`** — it sounds even for fades, but it cannot ramp to 0, which `minGainDb` requires.
- **One processor shared by all channels** — the smoothing state belongs to a channel; sharing it would make a ramp jump from one channel's gain to another's.

## Consequences

- `Engine` needs 8 stereo buffers of one block each; `prepare()` allocates them and must still not run while a block is rendered.
- A channel without an instrument is not processed, so its processor keeps the last gain. Its next ramp starts from there, which is inaudible because the channel was silent.
- The master processor uses the same class, so the pan and mute of the master track (#38, #39) can reuse it.
- The gain law and the ramp are covered by unit tests on rendered buffers; the real-time rules are, as before, guarded by review.
