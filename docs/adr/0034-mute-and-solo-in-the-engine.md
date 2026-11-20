# ADR-0034: Mute and solo in the engine

- **Status:** Accepted
- **Date:** 2026-11-20
- **Issue:** #39

## Context

Every channel's `MixerTrack` stores `mute` and `solo` ([ADR-0021](0021-mixer-track-state.md)), and the mixer strips already toggle them (#61), but `Engine::render` only applied the volume ([ADR-0025](0025-track-and-master-volume.md)). The rules for which channels are heard need one place that the engine, and later the GUI and the WAV export, can share. Silencing a channel must not click, and a channel that is unmuted in the middle of a sample must continue that sample.

## Decision

- We will add `bool isAudible(const Project& project, int channelIndex)` to `model` (`beatrix/model/MixerRules.h`), a pure function on the project:
  - solo is additive: while any channel is soloed, only soloed channels are heard;
  - mute wins over solo on the same channel, and a muted soloed channel still counts as soloed, so it keeps the other channels silent;
  - the master's `mute` and `solo` are ignored, as ADR-0021 says;
  - an invalid channel index is not audible (no assert).
- `Engine::mixChannels` gives the `MixerTrackProcessor` of a channel that is not audible a copy of its track with `volumeDb = minGainDb`. The channel therefore fades out and back in over the same 20 ms ramp as a volume change, and the first block after `prepare()` is silent at once.
- The instruments of inaudible channels keep receiving `update`, `noteOn`, `noteOff` and `render`, so unmuting mid-sample is seamless.

## Alternatives Considered

- **Skip inaudible channels when summing** — the literal "outputs silence", but the jump from full level to zero clicks, and the channel's processor would keep a stale gain.
- **Stop sending notes to inaudible channels** — saves CPU, but an unmuted channel would wait for its next step instead of continuing the sample it was playing.
- **The rules inside the engine** — the GUI (for example, dimming strips that solo silences) and the WAV export (#47) would have to repeat them.

## Consequences

- `mixChannels` scans for solo once per block with `anyChannelSoloed` and checks each channel with `isAudible(track, anySoloed)`; neither locks nor allocates.
- The first block after a `stop()` takes the gains at once (`MixerTrackProcessor::reset`), so a channel muted while stopped is silent from the first sample of the next playback.
- Mute and solo are smoothed like volume, so the last 20 ms of a muted channel are still heard fading out.
- Rules and engine behaviour are covered by `MixerRulesTests.cpp` and `EngineMixTests.cpp`.
