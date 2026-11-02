# ADR-0020: Channel instruments and default channel names

- **Status:** Accepted
- **Date:** 2026-11-02
- **Issue:** #55

## Context

Each channel plays either a sample or a synth. The sampler, the synth, the instrument editor and save and open all need the same parameter names and ranges, so they are fixed in the model before that work starts. Channels also need a name, and channels can be added and removed, so a default `Channel N` has to say what `N` is after a removal.

## Decision

- We will keep both `SamplerParams` and `SynthParams` in every `Channel`. `setInstrument` only changes which one is used.
- `Channel::setSampler` and `setSynth` store `clamped(params)`, so a channel never holds a value outside its range.
- `Channel::setName` trims the name and refuses an empty result. A `Channel` created outside `Project` is named `Channel 1`, so a name is never empty.
- `Project` names new channels `Channel N` with the lowest `N` that no channel uses. A number taken by a renamed channel is skipped.

## Alternatives Considered

- **Only the active instrument's parameters, for example in a `std::variant`** — smaller, but switching the type would lose the other instrument's settings.
- **`N` = number of channels + 1** — simpler, but after a removal the new channel can get a name that is already in use.
- **`N` = position in the rack, renumbered on removal** — the numbers would stay in order, but channels would change names without the user asking.

## Consequences

- Project files have to store both parameter sets (#45).
- Default names do not repeat when channels are added, but they can come back and appear out of order: after removing `Channel 1`, the new channel in the last row is `Channel 1`.
- Users can still give two channels the same name; only the defaults avoid repeats.
- `clamped()` does not handle NaN, because `std::clamp` passes it through. Values read from files need their own check in #46.
