# feat(app): reload samples when the device sample rate changes

- **Date:** 2026-12-01
- **Author:** @Tiramis1234
- **Issue:** #115
- **PR:** #143

## What was done

- `AudioHost` notices a device restart at a different sample rate and reports it on the message thread through `setSampleRateChangeHandler`; a restart at the same rate reports nothing.
- `SampleManager::reloadAll()` loads every sample again at the new rate; the old buffers keep playing until the new ones arrive, and results loaded at an old rate are dropped.
- `MainComponent` wires the two, so samples keep their pitch after the user changes the device or its rate in the audio settings dialog. Decision in ADR-0042.

## Interesting code

`src/app/src/AudioHost.cpp` — the device may start on another thread, so the change is only posted, and only when the rate really changed.

```cpp
void AudioHost::audioDeviceAboutToStart(juce::AudioIODevice* device)
{
    const auto sampleRate = device->getCurrentSampleRate();
    const auto blockSize = device->getCurrentBufferSizeSamples();
    const double previousRate = sampleRate_.exchange(sampleRate);
    if (sampleRate != previousRate)
    {
        triggerAsyncUpdate(); // aboutToStart may run off the message thread
    }
    engine_.prepare(sampleRate, blockSize);
    output_.setSize(2, blockSize);
}
```

## Notes

- The issue's contract had a public `onSampleRateChanged` member; clang-tidy rejects public data members, so it became `setSampleRateChangeHandler`, like the module's other handlers.
