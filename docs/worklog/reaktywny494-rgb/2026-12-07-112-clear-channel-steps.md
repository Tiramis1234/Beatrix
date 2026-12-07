# feat(app): clear a channel's steps

- **Date:** 2026-12-07
- **Author:** @reaktywny494-rgb
- **Issue:** #112
- **PR:** #155

## What was done

- `Pattern::clear()` turns all 16 steps off.
- `ChannelRack::clearChannelSteps(int)` clears one channel's pattern through `ProjectDocument::modify` and ignores an invalid index.
- The menu of a right click on a channel name now has `Clear steps` above `Remove channel`, so the user empties a channel in one action instead of clicking every active step. Other channels stay as they were, and clearing an empty channel sends no change notification.
- [ADR-0048](../../adr/0048-clear-a-channels-steps.md) records why the item is always enabled and why the index check sits in the rack.

## Interesting code

`src/app/src/ChannelRack.cpp` — the rack only checks the index; that an empty channel notifies no one comes from `ProjectDocument::modify`, which compares the project before and after.

```cpp
void ChannelRack::clearChannelSteps(int channelIndex)
{
    if (channelIndex < 0 || channelIndex >= document_.project().channelCount())
    {
        return;
    }
    // A channel with no steps on stays equal, so the document notifies no one.
    document_.modify([channelIndex](Project& project) { project.channel(channelIndex).pattern().clear(); });
}
```

## Notes

- `channel_menu_has_only_remove_channel` became `channel_menu_has_clear_steps_and_remove_channel`: the menu now has two items in a fixed order.
- The menu tests live in `tests/gui/ChannelRackChannelsTests.cpp` (not `ChannelRackTests.cpp` as the issue says), next to the `Remove channel` tests and their helpers.
- CI mutation score: model 100%, GUI 83%. Mull marked `document_.modify(...)` and `menu.addItem("Clear steps", ...)` as surviving `cxx_remove_void_call` mutants; both calls take a temporary `std::function` / `juce::String`, and removing them by hand fails the clear and channel menu tests, so they are Mull artefacts, as in #104.
