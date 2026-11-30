# feat(app): lay out the main window

- **Date:** 2026-10-28
- **Author:** @reaktywny494-rgb
- **Issue:** #28
- **PR:** #69

## What was done

- Added `BeatrixLookAndFeel` with the mockup colours and the embedded Space Grotesk and JetBrains Mono faces, set as the default look and feel in `Main.cpp` (ADR-0013).
- The fonts are embedded with `juce_add_binary_data`, so the window does not depend on fonts installed on the system.
- `MainComponent` stacks a fixed 72 px transport bar, the channel rack and the mixer, which share the remaining height at 450:380.
- `MainComponent` owns a `juce::ComponentBoundsConstrainer`, so the window cannot be resized below the layout's minimum.
- The old "three equal thirds" GUI test was replaced by four acceptance tests in `tests/gui/MainComponentLayoutTests.cpp`.

## Interesting code

`src/app/src/MainComponent.cpp` — the whole layout: the transport bar takes a fixed height and the rest is split by weight (`channelRackWeight = 450`, `mixerWeight = 380`).

```cpp
void MainComponent::resized()
{
    auto area = getLocalBounds();

    transportBar_.setBounds(area.removeFromTop(transportBarHeight));

    const auto channelRackHeight = area.getHeight() * channelRackWeight / (channelRackWeight + mixerWeight);
    channelRack_.setBounds(area.removeFromTop(channelRackHeight));
    mixerView_.setBounds(area);
}
```

## Notes

The first PR (#68) was closed before its checks ran; #69 is the same branch rebased on top of the merged #67. The review points from #68 that did not make it into #69 became #70.
