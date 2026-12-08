#pragma once

#include <beatrix/model/Project.h>

#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_core/juce_core.h>

#include <optional>

// The headless golden render: load a .btx project, render it offline with the exporter and compare it with a WAV
// that is committed in tests/e2e/golden/. The test (GoldenRenderTests.cpp) only reads the golden files;
// scripts/render-golden.sh writes them through the beatrix_render_golden tool.
namespace beatrix::e2e
{
// The export settings of every golden render.
inline constexpr double renderSampleRate = 44100.0;
inline constexpr int renderLoops = 2;

// Samples are compared as floats in -1..1. A difference up to this (-80 dBFS) is the same render: the exporter
// writes 24 bits (a step of 1.2e-7), and MSVC and GCC round the synth's sine, filter and resampling differently
// by orders of magnitude less than this. Moving a note by one sample or changing a gain by 0.1 dB is far above it.
inline constexpr float tolerance = 1.0e-4F;

struct LoadedProject
{
    std::optional<beatrix::Project> project; // empty on error
    juce::String error;                      // set when project is empty
};

// Reads a .btx file. A missing file, invalid JSON or a missing sample is an error, not a warning, because the
// golden render must not silently drop a channel.
LoadedProject loadProjectFile(const juce::File& file);

struct RenderedWav
{
    juce::MemoryBlock wav; // the bytes of the WAV file
    juce::String error;    // set when the render failed
};

// Renders the project like the app's Export WAV does, with renderSampleRate and renderLoops, loading each sampler
// channel's file at that rate.
RenderedWav renderProject(const beatrix::Project& project);

struct DecodedWav
{
    juce::AudioBuffer<float> audio;
    double sampleRate = 0.0;
    juce::String error; // set when the data is not a readable WAV
};

DecodedWav decodeWav(const juce::MemoryBlock& wav);

// The largest absolute difference between two buffers over their channels. A shorter buffer counts as followed by
// silence, so the rendered tail may end one block earlier or later than the golden one. The channel counts must
// match.
float maxDifference(const juce::AudioBuffer<float>& a, const juce::AudioBuffer<float>& b);
} // namespace beatrix::e2e
