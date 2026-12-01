# feat(model): add channel names, instruments and parameters

- **Date:** 2026-11-02
- **Author:** @PanMikolaj
- **Issue:** #55
- **PR:** #87

## What was done

- Each `Channel` now has a name, an instrument type (sampler or synth) and the parameters of both instruments (`InstrumentParams.h`).
- `clamped()` keeps every parameter in the ranges from the issue, and the setters store clamped values.
- New channels are named `Channel N` with the lowest free number; a number taken by a renamed channel is skipped.
- The sampler, synth, instrument editor and save and open now share one set of parameter names and ranges.
- Recorded the naming and instrument decisions in ADR-0020.

## Interesting code

`src/model/src/Project.cpp` — the lowest free channel number. The loop always ends, because there are fewer channels than numbers to try.

```cpp
juce::String Project::nextChannelName() const
{
    // Ends because there are fewer channels than numbers to try.
    for (int number = 1;; ++number)
    {
        const juce::String candidate = "Channel " + juce::String(number);
        const bool isTaken =
            std::ranges::any_of(channels, [&candidate](const Channel& channel) { return channel.name() == candidate; });

        if (!isTaken)
        {
            return candidate;
        }
    }
}
```

## Notes

The one surviving mutant (`<` to `<=` in the constructor loop) is equivalent: `addChannel()` refuses a ninth channel anyway. The enums got `std::uint8_t` as their base type to satisfy clang-tidy.
