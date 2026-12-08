# test(e2e): add golden wav render test

- **Date:** 2026-12-08
- **Author:** @spyoox
- **Issue:** #48
- **PR:** #161

## What was done

- Added a golden project, `tests/e2e/projects/golden.btx`, with three sampler channels (the shipped kit) and two synth channels.
- `GoldenRenderTests.cpp` loads it with `loadProjectJson`, renders it with `WavExporter` and compares it with the committed `tests/e2e/golden/golden.wav` within a documented tolerance of 1e-4 (-80 dBFS).
- `scripts/render-golden.sh` and the `beatrix_render_golden` tool regenerate the golden file; the tests never write it.
- The test runs in `beatrix_e2e_tests` (label `e2e`), so the `linux` and `windows` jobs run it. Added ADR-0053, a README for `tests/e2e` and a step in the testing guide.

## Interesting code

`tests/e2e/GoldenRender.cpp` — the comparison treats the shorter render as followed by silence, so the tail may end a block earlier on another compiler, but a tail that really differs still fails.

```cpp
float maxDifference(const juce::AudioBuffer<float>& a, const juce::AudioBuffer<float>& b)
{
    const int samples = std::max(a.getNumSamples(), b.getNumSamples());
    float largest = 0.0F;
    for (int channel = 0; channel < a.getNumChannels(); ++channel)
    {
        for (int sample = 0; sample < samples; ++sample)
        {
            const float left = sample < a.getNumSamples() ? a.getSample(channel, sample) : 0.0F;
            const float right = sample < b.getNumSamples() ? b.getSample(channel, sample) : 0.0F;
            largest = std::max(largest, std::abs(left - right));
        }
    }
    return largest;
}
```

## Notes

- The golden file was rendered on Windows (MSVC); the `linux` CI job checks it with GCC.
- Raising one channel by 0.1 dB changes the render by 3.8e-3 and moving one step by 0.6, against a tolerance of 1e-4, so the test would notice both.
- `AGENTS.md` still says "E2E tests: TBD (#48)"; only the owner can change that file.