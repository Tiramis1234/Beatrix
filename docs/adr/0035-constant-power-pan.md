# ADR-0035: Constant-power pan

- **Status:** Accepted
- **Date:** 2026-11-20
- **Issue:** #38

## Context

Every `MixerTrack` stores `pan` from −1 (hard left) to +1 (hard right) ([ADR-0021](0021-mixer-track-state.md)), and the mixer strips already change it (#61), but `MixerTrackProcessor` only applied the volume ([ADR-0025](0025-track-and-master-volume.md)). The issue asks for the constant-power law `left = cos θ`, `right = sin θ`, `θ = (pan + 1) · π/4`, smoothed like volume. That law puts a centred track at cos(π/4) ≈ 0.707, about −3 dB, in each channel. The master uses the same processor but has no pan control ([architecture](../architecture.md#mixer)), so it would lose 3 dB for nothing.

## Decision

- `MixerTrackProcessor::process` applies the pan law exactly as the issue states: the left channel is multiplied by `cos θ` and the right channel by `sin θ`, on top of the volume. A centred track is therefore about 3 dB quieter than before; hard left keeps the left channel at full level and silences the right.
- A stereo source is panned like a balance control: each channel keeps its own signal and only its gain changes, so hard left drops the right channel of a stereo sample.
- The pan follows `track.pan` through its own `juce::SmoothedValue` with the same 20 ms linear ramp as the gain, and the angle is computed for every sample, so a pan change makes no click and the power stays constant during the ramp. The first block after `prepare()` or `reset()` takes the pan at once, like the volume.
- `MixerTrackProcessor` gets `explicit MixerTrackProcessor(bool appliesPan = true)`. `Engine` builds its master processor with `false`, so the master keeps both channels at the volume gain; channel processors keep the default.

## Alternatives Considered

- **Normalise the law by √2** — the centre would stay at 0 dB, but hard left or right would add 3 dB, and with the +6 dB volume maximum a track could reach +9 dB and clip. It also departs from the formula in the issue.
- **Smooth the left and right gains instead of the pan** — two linear gain ramps are cheaper, but the power dips in the middle of a sweep across the centre.
- **A true stereo panner that mixes the two channels** — more code, and nothing in the MVP needs it.
- **Apply pan to the master** — the master has no pan control, so it would only lose 3 dB.

## Consequences

- The whole mix of centred channels is about 3 dB quieter than with volume alone; engine tests expect `centreGain = cos(π/4)` per channel.
- `std::cos` and `std::sin` run for every sample of every channel processor. They do not lock or allocate, so they are safe on the audio thread, and nine channels cost little.
- Behaviour is covered by `MixerTrackProcessorTests.cpp` (hard left and right, centre, constant power, first block, smoothing, master without pan) and the scaled levels in `EngineMixTests.cpp`, `EngineRenderTests.cpp`, `SampleManagerTests.cpp` (GUI) and `PlaybackRenderTests.cpp` (e2e).
