# feat(model): open .btx projects

- **Date:** 2026-12-07
- **Author:** @Tiramis1234
- **Issue:** #46
- **PR:** #154

## What was done

- `loadProjectJson` reads a `.btx` file back into a `Project`, or explains which value is wrong.
- A user opens a project with Ctrl+O. A broken file leaves the current project as it was, and missing samples are listed in a warning.
- A version 1 fixture guards the format against later changes.

## Interesting code

`src/model/src/ProjectFile.cpp` — each value carries its place in the file, so every error can name it.

```cpp
// A value together with its place in the file, such as "channels[2].synth.note", for the error message.
struct Node
{
    juce::var value;
    juce::String path;
};
```

## Notes

`juce::JSON::parse` accepts an empty text and ignores anything after the top-level object, so the loader checks both itself.
