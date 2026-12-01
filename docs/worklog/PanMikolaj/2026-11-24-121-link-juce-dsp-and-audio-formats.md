# chore(engine): link juce_dsp and juce_audio_formats

- **Date:** 2026-11-24
- **Author:** @PanMikolaj
- **Issue:** #121
- **PR:** #127

## What was done

- `engine` now links `beatrix::juce` itself, so its JUCE dependencies (`juce_audio_basics`, `juce_audio_formats`, `juce_dsp`) are stated on the target instead of coming in through `model`.
- The JUCE modules are still compiled once, in `beatrix_juce`.
- Removed the known gap from `docs/status.md` and updated the dependencies in `docs/modules/engine.md`.
- The synth work (#41, #42) can now use `juce_dsp` from `engine`.

## Interesting code

`src/engine/CMakeLists.txt` — the whole change is one line and a comment.

```cmake
target_include_directories(engine PUBLIC include)
# beatrix::juce brings juce_audio_basics, juce_audio_formats and juce_dsp, compiled once there.
target_link_libraries(engine PUBLIC beatrix::model beatrix::juce)
```

## Notes

Configuration only, so no new tests. Checked by temporarily including `juce_dsp` and using `StateVariableTPTFilter` in `engine`, then reverting it.
