# feat(app): drop a sample file onto a channel row

- **Date:** 2026-12-08
- **Author:** @reaktywny494-rgb
- **Issue:** #114
- **PR:** #162

## What was done

- `ChannelRack` is now a `juce::FileDragAndDropTarget`: dropping one `.wav`, `.aiff`, `.aif` or `.flac` file (any letter case) on a row sets that channel's sample path, keeps its gain, switches it to the sampler and renames it to the file name.
- Several files, other file types and drops above or below the rows are ignored.
- The row under a valid drag is filled with the accent colour; `dropTargetChannel()` reports it for the GUI tests.
- `tests/gui/ChannelRackDropTests.cpp`, [ADR-0054](../../adr/0054-drop-a-sample-on-a-channel-row.md), the app module docs and the status page.

## Interesting code

`src/app/src/ChannelRack.cpp` — the drop only writes the model; `SampleManager` sees the new path and loads the file.

```cpp
void ChannelRack::filesDropped(const juce::StringArray& files, int /*x*/, int y)
{
    setDropTarget(-1);
    const int channel = isInterestedInFileDrag(files) ? channelAt(y) : -1;
    if (channel < 0)
    {
        return;
    }
    const juce::File file(files[0]);
    const auto& path = file.getFullPathName();
    const auto name = file.getFileNameWithoutExtension();
    // Named, not a temporary, so Mull removes the call rather than the function's destructor.
    const std::function<void(Channel&)> loadSample = [&path, &name](Channel& model)
    {
        auto sampler = model.sampler();
        sampler.samplePath = path;
        model.setSampler(sampler);
        model.setInstrument(InstrumentType::sampler);
        model.setName(name);
    };
    modifyChannel(document_, channel, loadSample);
}
```

## Notes

- Renaming the channel goes beyond the issue's acceptance criteria; it was proposed in a comment on #114.
- Mutation testing and the Linux coverage gate run in CI; locally only the Windows build and tests ran.
- The first CI mutation run scored 87% with 8 survivors. Tests for the first row, the top edge of the rows and the highlight colour and width killed five of them (checked by applying each by hand), and naming the `std::function` passed to `modifyChannel` removes the Mull artefact seen in #104 and #112. The `<=` in `rowHeight()` is equivalent and the `repaint()` in `setDropTarget` cannot be observed without a window.
