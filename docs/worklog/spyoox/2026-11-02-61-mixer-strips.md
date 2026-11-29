# feat(app): add the mixer strips

- **Date:** 2026-11-02
- **Author:** @spyoox
- **Issue:** #61
- **PR:** #98

## What was done

- Added `MixerStrip` (name, pan, mute, solo and a volume fader for one track) and `MixerView`, which shows one strip per channel and the master, side by side.
- Every control writes the model through `ProjectDocument::modify`, so the model's clamping applies.
- `MixerView` listens to the document and refreshes the controls without writing back. It rebuilds the strips when the channel count changes.
- The fader runs from `-60 dB` (shown as `-∞ dB`) to `+6 dB`; double-clicking the fader or the pan control resets it.
- The master strip shows only its name and fader, because nothing reads its pan, mute or solo.
- Recorded the decision in ADR-0027.

## Interesting code

`src/app/src/MixerStrip.cpp` — the fader changes one field of the track and stores it through the document. The text above the fader switches to `-∞ dB` at the bottom of the range.

```cpp
fader_.setSliderStyle(juce::Slider::LinearVertical);
fader_.setTextBoxStyle(juce::Slider::TextBoxBelow, true, 80, valueBoxHeight);
fader_.setRange(minGainDb, maxGainDb);
fader_.setDoubleClickReturnValue(true, 0.0);
fader_.textFromValueFunction = decibelText;
fader_.onValueChange = [this]
{ edit([value = static_cast<float>(fader_.getValue())](MixerTrack& track) { track.volumeDb = value; }); };
```

## Notes

The GUI mutation score was 83%, with the surviving mutants justified in the pull request.
