# feat(app): show the project file name in the transport bar

- **Date:** 2026-12-07
- **Author:** @reaktywny494-rgb
- **Issue:** #111
- **PR:** #152

## What was done

- The project file name label (added in #45) now looks as in the mockup: JetBrains Mono, 12 px, plain, `colours::muted`.
- It moved to the left edge of the transport bar, before Stop, where the logo from #113 will sit in front of it.
- After Save the label's tooltip is the file's full path; `untitled.btx` has no tooltip.
- `MainComponent` owns a `juce::TooltipWindow`, so tooltips are shown in the app at all.
- In a narrow window the label takes only the width the controls leave (up to 160 px), so the tempo never slides under the master meter at the 1024 px minimum.

## Interesting code

`src/app/src/TransportBar.cpp` — the label sits first but is sized last: it gets what Stop, Play, the counter and the tempo leave.

```cpp
const int tempoPanelWidth = (tempoButtonWidth * 2) + tempoWidth + bpmCaptionWidth;
// Stop, Play, the counter and the tempo with their gaps, the gap before the file name and the one after the tempo.
const int controlsWidth =
    (buttonSize * 2) + gap + (gap * 2) + counterWidth + (gap * 2) + tempoPanelWidth + (gap * 2 * 2);
const int fileNameWidth = juce::jlimit(0, projectFileNameWidth, area.getWidth() - controlsWidth);
projectFileName_.setBounds(area.removeFromLeft(fileNameWidth));
area.removeFromLeft(gap * 2);
stop_.setBounds(area.removeFromLeft(buttonSize));
```

## Notes

- Moving the label to the left first broke `master_meter_sits_between_the_tempo_and_the_audio_settings`: at 1024 px a fixed 160 px label pushed the tempo under the meter. Sizing it from the leftover space fixed that.
- At 1024 px the label is about 90 px wide, enough for `untitled.btx`; longer names are cut and the tooltip shows the full path. #113 has to find room for the logo the same way.
