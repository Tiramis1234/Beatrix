# feat(app): add and remove channels in the channel rack

- **Date:** 2026-11-30
- **Author:** @spyoox
- **Issue:** #117
- **PR:** #140

## What was done

- Added a `+ Add channel` button under the last row of the rack. It adds an empty sampler channel through `Project::addChannel` and is disabled at eight channels.
- A right click on a channel name opens a menu with `Remove channel`, which removes that channel through `Project::removeChannel`. The item is disabled for the last channel left.
- The rack keeps a 28 px footer for the button at every channel count, so the rows do not jump when the button is disabled. At the minimum window size the rows shrank from 32 to 29 px, so the exact-geometry tests of the rack were updated.
- The mixer, the engine and the sample loading follow the channel count without changes, as the existing listeners already did. A test removes the first channel of the default kit and checks that the snare plays on the first channel exactly as in a project built without the kick.
- Recorded the decision in ADR-0041.

## Interesting code

`src/app/src/ChannelRack.cpp` — the menu is built without being shown, so the tests can read its items and call their actions. The action holds a `SafePointer`, because an open popup menu can call back after the rack is gone.

```cpp
juce::PopupMenu ChannelRack::channelMenu(int channel)
{
    juce::PopupMenu menu;
    const bool canRemove = rows_.size() > 1;
    menu.addItem("Remove channel", canRemove, false,
                 [rack = SafePointer<ChannelRack>(this), channel]
                 {
                     if (rack != nullptr)
                     {
                         rack->removeChannel(channel);
                     }
                 });
    return menu;
}
```

## Notes

The Linux CI formatter and `clang-tidy` are version 18, while Visual Studio ships 17, and they disagreed twice in the previous pull request. This time I installed `clang-format` and `clang-tidy` 18.1.8 with `pip install --user` and ran them before pushing.
