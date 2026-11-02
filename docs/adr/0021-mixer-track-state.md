# ADR-0021: Mixer track state in the model

- **Status:** Accepted
- **Date:** 2026-11-02
- **Issue:** #56

## Context

The engine's gain, pan and solo logic (#37–#39), the mixer strips (#61) and save and open (#45) all need the same mixer values, so they are fixed in the model before that work starts. Every channel has a mixer track, and the project has a master track that only uses its volume in the MVP.

## Decision

- We will use one `MixerTrack` struct for channels and the master: `volumeDb`, `pan`, `mute`, `solo`.
- `volumeDb` uses the existing `minGainDb` and `maxGainDb` (−60 to +6 dB). `minGainDb` means silence.
- `Channel::setMixer` and `Project::setMaster` store `clamped(track)`, so a track never holds a value outside its range.
- The model stores values only. Gain law, smoothing, pan law and solo rules belong to the engine.

## Alternatives Considered

- **A separate master type with only a volume** — it would state the MVP limit in the type, but #45 and #61 would need two code paths, and a master pan or mute later would change the type.
- **Linear gain instead of decibels** — convenient for the engine, but the GUI, the clamp limits and the project file all work in decibels.

## Consequences

- The master stores `pan`, `mute` and `solo` that nothing reads in the MVP. The engine and the GUI have to ignore them.
- Project files can store channels and the master in the same format (#45).
- `clamped()` does not handle NaN, as in ADR-0020. Values read from files need their own check in #46.
