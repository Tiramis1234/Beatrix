# feat(app): add the audio settings dialog

- **Date:** 2026-11-17
- **Author:** @Tiramis1234
- **Issue:** #36
- **PR:** #122

## What was done

- Added an **Audio settings** button to the transport bar that opens a dialog for the output device, sample rate and buffer size (`juce::AudioDeviceSelectorComponent`).
- `AudioSettingsStore` saves every change to the user settings (`~/.config/Beatrix` on Linux, `%APPDATA%` on Windows), never to the project, and restores it on start; a missing device falls back to the default one.
- GUI tests run against a fake audio device type, so no sound card is needed. Decision in ADR-0033.

## Interesting code

`src/app/src/AudioSettings.cpp` — saving and restoring the device setup.

```cpp
void AudioSettingsStore::save(const juce::AudioDeviceManager& deviceManager)
{
    // The manager has no state to give while it still uses the default device.
    if (const auto state = deviceManager.createStateXml())
    {
        settings_.setValue(stateKey, state.get());
        settings_.saveIfNeeded();
    }
}

void AudioSettingsStore::restore(juce::AudioDeviceManager& deviceManager)
{
    // Output only, stereo. A stored device that is gone falls back to the default one.
    const auto state = settings_.getXmlValue(stateKey);
    deviceManager.initialise(0, 2, state.get(), true);
}
```

## Notes

Samples are still resampled only on load, so a new device rate plays them at the wrong pitch; follow-up in #115.
