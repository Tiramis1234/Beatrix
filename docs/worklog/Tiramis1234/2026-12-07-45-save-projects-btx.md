# feat(model): save projects as .btx

- **Date:** 2026-12-07
- **Author:** @Tiramis1234
- **Issue:** #45
- **PR:** #TBD

## What was done

- `saveProjectJson(project, projectFile)` in `model` writes the project as versioned JSON (`formatVersion: 1`). It stores the tempo, the master, and for every channel its name, instrument, 16 steps, all sampler and synth parameters and its mixer track. No GUI state is stored. The format is documented in ADR-0044.
- Sample paths are written relative to the `.btx` file, with `/` on every platform, so a project folder can be moved.
- `MainComponent` saves with Ctrl+S (to the current file, or Save As when untitled) and Ctrl+Shift+S (always asks, adds `.btx`). The dialog, the writer and the error report are injected, so the GUI tests use fakes.
- In the app the writer goes through a temporary file, so a failed save keeps the old file, and an alert shows the path that could not be saved.
- The transport bar shows the file name, `untitled.btx` until the first save, with the API from #111's contract.
- The contract was agreed in comments on #45 and #111, and the issue's test plan gained the extra tests.

## Interesting code

`src/model/src/ProjectFile.cpp` — paths become relative to the project and portable between Windows and Linux. An empty or already relative path is kept, because `juce::File` only takes absolute paths.

```cpp
juce::String portableSamplePath(const juce::String& samplePath, const juce::File& projectFile)
{
    if (!juce::File::isAbsolutePath(samplePath))
    {
        return samplePath;
    }
    return juce::File(samplePath)
        .getRelativePathFrom(projectFile.getParentDirectory())
        .replaceCharacter('\\', '/');
}
```

## Notes

- `saveProject()` cannot return the result on an untitled project, because the file dialog is asynchronous. It starts Save As and returns `false`, which #116 treats as "not saved".
- The shortcuts are handled in `MainComponent::keyPressed`, so they do not work while the instrument editor window or a text field has focus.
- Two guard tests (`save_without_a_chooser_or_writer_keeps_untitled`, `dialog_answer_after_close_is_ignored`) were added after the code they cover. Removing the guards makes both fail.
