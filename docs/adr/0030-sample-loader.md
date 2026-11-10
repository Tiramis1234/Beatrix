# ADR-0030: Loading sample files

- **Status:** Accepted
- **Date:** 2026-11-10
- **Issue:** #32

## Context

`SamplerInstrument` ([ADR-0026](0026-sampler-instrument.md)) plays a `juce::AudioBuffer<float>` that is already at the engine sample rate, but nothing turned a user's file into such a buffer. The architecture names WAV, AIFF and FLAC and asks for resampling to the device rate on load ([architecture.md](../architecture.md)). Unit tests must not touch the real filesystem, and a missing or broken file must not crash the app.

## Decision

- We will add `beatrix::SampleLoader` to `engine`. It takes a `StreamOpener` (`std::function` from a path to a `juce::InputStream`, null when the file cannot be opened), so the app passes one that opens real files and the tests pass in-memory streams.
- `load(path, targetSampleRate)` returns a `SampleLoadResult`: the audio as a `std::shared_ptr<const juce::AudioBuffer<float>>` (the type `setSample` takes), or a null buffer and an error message that names the path. "Cannot open" is for a stream that could not be opened; "not a supported audio file" is for data that no reader accepts.
- The loader registers only the WAV, AIFF and FLAC formats of `juce_audio_formats`, so the formats are the same on every platform.
- Mono stays mono (the sampler plays it on both outputs). A file with more than two channels keeps its first two.
- A file at another sample rate is resampled with one `juce::LagrangeInterpolator` per channel, to `round(length * target / source)` frames. A file already at the target rate is copied without interpolation.
- Loading reads the whole file and allocates, so it runs off the audio thread (the app calls it, #34).

## Alternatives Considered

- **`juce::WindowedSincInterpolator`** — better quality, but slower and harder to check in tests; Lagrange is enough for short drum samples.
- **Reject files with more than two channels** — safe, but a user would lose a file the sampler can still play; taking the first two is predictable.
- **`AudioFormatManager::registerBasicFormats()`** — would also open Ogg, MP3 or platform formats on some systems, so behaviour would depend on the platform.
- **Pass `juce::File` instead of a stream opener** — the tests would need real files on disk.

## Consequences

- The app needs a `StreamOpener` for real files and decides when to load (#34). Until then `Channel::sampler().samplePath` is not used.
- The interpolator adds a few frames of latency at the start of a resampled sample, and frames after the end of the source read as silence, so the tail is slightly softened. This is inaudible for one-shots.
- The whole file is kept in memory; long files cost memory, which is acceptable for one-shot samples.
