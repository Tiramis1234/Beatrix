# feat(app): rename channels

- **Date:** 2026-11-21
- **Author:** @reaktywny494-rgb
- **Issue:** #44
- **PR:** #125

## What was done

- A double-click on a channel name in the rack edits it in place; Enter or losing focus confirms, Escape discards, like the tempo field.
- The new name goes through `ProjectDocument::modify` and `Channel::setName`, so the mixer strip shows it as well.
- An empty or blank name is rejected by the model and the rack shows the kept name again.
- A project change from elsewhere does not close an open name editor, so the typed text is not lost.
- Five GUI tests in `tests/gui/RenameChannelTests.cpp` and ADR-0036. Mutation score 85%.

## Interesting code

`src/app/src/ChannelRack.cpp` — a rejected name changes nothing in the project, so no listener runs; the rack refreshes the row itself to show the old name again.

```cpp
void ChannelRack::renameChannel(int channel)
{
    const auto name = rows_.at(static_cast<std::size_t>(channel)).name->getText();
    document_.modify([channel, &name](Project& project) { project.channel(channel).setName(name); });
    // A rejected (empty) name leaves the project as it was, so no listener runs; show the kept name again.
    refreshRow(document_.project(), channel);
}
```

## Notes

Enter and the editor's own focus loss arrive as posted messages, which the GUI tests do not dispatch, so the tests confirm a rename the way a click outside the open editor does it.
