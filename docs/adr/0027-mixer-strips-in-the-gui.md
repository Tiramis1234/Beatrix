# ADR-0027: Mixer strips in the GUI

- **Status:** Accepted
- **Date:** 2026-11-02
- **Issue:** #61

## Context

The mixer shows one strip per channel plus the master and edits the `MixerTrack` values from [ADR-0021](0021-mixer-track-state.md). The model can change under it (opening a project, adding or removing a channel), so the strips cannot only write; they have to follow the document. Peak meters (#40) and renaming (#44) will extend the same components.

## Decision

- We will add `MixerStrip` (one track: name, pan, mute, solo, volume fader) and let `MixerView` own one strip per channel plus a master strip, in channel order.
- Controls write through `ProjectDocument::modify`: the strip reads its `MixerTrack`, changes one field and stores it with `Channel::setMixer` or `Project::setMaster`, so the model's clamping applies.
- `MixerView` is the only `ProjectDocument::Listener`. On every change it refreshes all strips; when the channel count changed it first rebuilds the strips. Strips update their controls with `dontSendNotification`, so a model change never writes back.
- The fader runs from −60 dB (shown as −∞ dB) to +6 dB, as `minGainDb` and `maxGainDb`; double-clicking a fader or the pan control resets it to 0.
- The master strip shows only its name and the fader. Its pan, mute and solo exist but are hidden, because the engine ignores them in the MVP (ADR-0021). The mockup draws them on the master.
- GUI tests drive the controls through their `juce::Slider` and `juce::Button` accessors and read the document.

## Alternatives Considered

- **Each strip is its own listener** — no refresh loop in the view, but every strip would also have to notice that its channel was removed, and the rebuild would live in two places.
- **Show the master's pan, mute and solo, as in the mockup** — matches the picture, but the controls would change values that nothing reads.
- **Update only the strips whose track changed** — fewer control updates, but a project has at most 8 channels and `Slider::setValue` is cheap, so the comparison is not worth the code.

## Consequences

- #40 adds the meters and #44 the editable name inside `MixerStrip`; both keep the `MixerView` ownership and listener as they are.
- Rebuilding the strips on a channel count change drops any control state that is not in the model, such as a drag in progress.
- The master pan, mute and solo cannot be reached from the GUI; if the engine ever uses them, the strip has to show them.
