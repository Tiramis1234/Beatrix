# feat(app): show the logo in the transport bar and as the window icon

- **Date:** 2026-12-08
- **Author:** @PanMikolaj
- **Issue:** #113
- **PR:** #182

## What was done

- Took over #113 after the first attempt (PR #163) was closed, and wrote it again from `main`, test-first.
- Added `assets/images/LogoMark.png`: the logo mark alone (six bars, the tallest pink), 256×256 on a transparent background, rasterised from the mockup's SVG and embedded in `beatrix_binary_data`.
- `beatrix::logoImage()` returns the embedded mark; the transport bar draws it at 30 px at its left edge, before the file name.
- The main window, the taskbar and the executable use the mark as their icon.
- Documented in ADR-0055 and `docs/ui/README.md`.

## Interesting code

`src/app/src/Logo.cpp`: the resource is looked up by name through a declaration of the generated function, so clang-tidy, which runs without a build in CI, never needs the generated `BinaryData.h` (the reason the first attempt failed `format-lint`).

```cpp
namespace BeatrixBinaryData
{
const char* getNamedResource(const char* resourceNameUTF8, int& dataSizeInBytes);
} // namespace BeatrixBinaryData

juce::Image logoImage()
{
    int size; // NOLINT(cppcoreguidelines-init-variables): always set by getNamedResource below
    const auto* data = BeatrixBinaryData::getNamedResource(logoMarkResource, size);
    // The cache decodes the PNG once for the transport bar and the window icon.
    return juce::ImageCache::getFromMemory(data, size);
}
```

## Notes

- Only the mark is drawn, without the mockup's "beatrix" wordmark, so the file name keeps its room; at the 1024 px minimum width "untitled.btx" is still shortened.
- Mull mutated any initial value of `size` (`= 0`, then `{}`), which `getNamedResource` always overwrites, so the variable is left uninitialised with a justified `NOLINT`. The `setImage` argument is a named image so Mull removes the call, not a temporary's destructor.
- On Windows' light title bar the cream bars are faint at 16 px; an icon on a tile would be a follow-up.
