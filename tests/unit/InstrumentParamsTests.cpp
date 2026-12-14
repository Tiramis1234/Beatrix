#include <beatrix/model/InstrumentParams.h>

#include <catch2/catch_test_macros.hpp>

namespace
{
beatrix::SamplerParams samplerWithGain(float gainDb)
{
    beatrix::SamplerParams params;
    params.gainDb = gainDb;
    return params;
}

beatrix::SamplerParams samplerWithPitch(float semitones)
{
    beatrix::SamplerParams params;
    params.pitchSemitones = semitones;
    return params;
}

template <typename Field, typename Value>
beatrix::SynthParams clampedSynth(Field field, Value value)
{
    beatrix::SynthParams params;
    params.*field = value;
    return beatrix::clamped(params);
}
} // namespace

TEST_CASE("parameter_defaults_match_the_table")
{
    const beatrix::SamplerParams sampler;
    CHECK(sampler.samplePath.isEmpty());
    CHECK(sampler.gainDb == 0.0F);
    CHECK(sampler.pitchSemitones == 0.0F);

    const beatrix::SynthParams synth;
    CHECK(synth.waveform == beatrix::Waveform::saw);
    CHECK(synth.attackMs == 5.0F);
    CHECK(synth.decayMs == 200.0F);
    CHECK(synth.sustain == 0.7F);
    CHECK(synth.releaseMs == 100.0F);
    CHECK(synth.cutoffHz == 5000.0F);
    CHECK(synth.resonance == 0.2F);
    CHECK(synth.gainDb == 0.0F);

    CHECK(beatrix::clamped(sampler) == sampler);
    CHECK(beatrix::clamped(synth) == synth);
}

TEST_CASE("synth_note_defaults_to_c3")
{
    CHECK(beatrix::SynthParams().note == 48);
}

TEST_CASE("sampler_gain_is_clamped")
{
    CHECK(beatrix::clamped(samplerWithGain(-60.5F)).gainDb == -60.0F);
    CHECK(beatrix::clamped(samplerWithGain(-60.0F)).gainDb == -60.0F);
    CHECK(beatrix::clamped(samplerWithGain(6.0F)).gainDb == 6.0F);
    CHECK(beatrix::clamped(samplerWithGain(6.5F)).gainDb == 6.0F);
}

TEST_CASE("pitch_is_clamped_to_24_semitones")
{
    CHECK(beatrix::minPitchSemitones == -24.0F);
    CHECK(beatrix::maxPitchSemitones == 24.0F);
    CHECK(beatrix::clamped(samplerWithPitch(-24.5F)).pitchSemitones == -24.0F);
    CHECK(beatrix::clamped(samplerWithPitch(-24.0F)).pitchSemitones == -24.0F);
    CHECK(beatrix::clamped(samplerWithPitch(7.5F)).pitchSemitones == 7.5F);
    CHECK(beatrix::clamped(samplerWithPitch(24.0F)).pitchSemitones == 24.0F);
    CHECK(beatrix::clamped(samplerWithPitch(24.5F)).pitchSemitones == 24.0F);
}

TEST_CASE("clamping_keeps_the_sample_path")
{
    beatrix::SamplerParams params;
    params.samplePath = "samples/kick.wav";
    params.gainDb = 100.0F;

    CHECK(beatrix::clamped(params).samplePath == "samples/kick.wav");
}

TEST_CASE("synth_parameters_are_clamped_to_their_ranges")
{
    using beatrix::SynthParams;

    CHECK(clampedSynth(&SynthParams::attackMs, -1.0F).attackMs == 0.0F);
    CHECK(clampedSynth(&SynthParams::attackMs, 2000.0F).attackMs == 2000.0F);
    CHECK(clampedSynth(&SynthParams::attackMs, 2001.0F).attackMs == 2000.0F);

    CHECK(clampedSynth(&SynthParams::decayMs, -1.0F).decayMs == 0.0F);
    CHECK(clampedSynth(&SynthParams::decayMs, 5000.0F).decayMs == 5000.0F);
    CHECK(clampedSynth(&SynthParams::decayMs, 5001.0F).decayMs == 5000.0F);

    CHECK(clampedSynth(&SynthParams::sustain, -0.1F).sustain == 0.0F);
    CHECK(clampedSynth(&SynthParams::sustain, 1.0F).sustain == 1.0F);
    CHECK(clampedSynth(&SynthParams::sustain, 1.1F).sustain == 1.0F);

    CHECK(clampedSynth(&SynthParams::releaseMs, -1.0F).releaseMs == 0.0F);
    CHECK(clampedSynth(&SynthParams::releaseMs, 5000.0F).releaseMs == 5000.0F);
    CHECK(clampedSynth(&SynthParams::releaseMs, 5001.0F).releaseMs == 5000.0F);

    CHECK(clampedSynth(&SynthParams::cutoffHz, 19.0F).cutoffHz == 20.0F);
    CHECK(clampedSynth(&SynthParams::cutoffHz, 20.0F).cutoffHz == 20.0F);
    CHECK(clampedSynth(&SynthParams::cutoffHz, 20000.0F).cutoffHz == 20000.0F);
    CHECK(clampedSynth(&SynthParams::cutoffHz, 20001.0F).cutoffHz == 20000.0F);

    CHECK(clampedSynth(&SynthParams::resonance, -0.1F).resonance == 0.0F);
    CHECK(clampedSynth(&SynthParams::resonance, 1.0F).resonance == 1.0F);
    CHECK(clampedSynth(&SynthParams::resonance, 1.1F).resonance == 1.0F);

    CHECK(clampedSynth(&SynthParams::gainDb, -60.5F).gainDb == -60.0F);
    CHECK(clampedSynth(&SynthParams::gainDb, -60.0F).gainDb == -60.0F);
    CHECK(clampedSynth(&SynthParams::gainDb, 6.0F).gainDb == 6.0F);
    CHECK(clampedSynth(&SynthParams::gainDb, 6.5F).gainDb == 6.0F);

    CHECK(clampedSynth(&SynthParams::note, -1).note == 0);
    CHECK(clampedSynth(&SynthParams::note, 0).note == 0);
    CHECK(clampedSynth(&SynthParams::note, 127).note == 127);
    CHECK(clampedSynth(&SynthParams::note, 128).note == 127);
}

TEST_CASE("changing_any_parameter_makes_params_differ")
{
    using beatrix::SynthParams;
    const SynthParams synth;

    CHECK_FALSE(clampedSynth(&SynthParams::waveform, beatrix::Waveform::sine) == synth);
    CHECK_FALSE(clampedSynth(&SynthParams::attackMs, 6.0F) == synth);
    CHECK_FALSE(clampedSynth(&SynthParams::decayMs, 201.0F) == synth);
    CHECK_FALSE(clampedSynth(&SynthParams::sustain, 0.5F) == synth);
    CHECK_FALSE(clampedSynth(&SynthParams::releaseMs, 101.0F) == synth);
    CHECK_FALSE(clampedSynth(&SynthParams::cutoffHz, 5001.0F) == synth);
    CHECK_FALSE(clampedSynth(&SynthParams::resonance, 0.3F) == synth);
    CHECK_FALSE(clampedSynth(&SynthParams::gainDb, -1.0F) == synth);
    CHECK_FALSE(clampedSynth(&SynthParams::note, 60) == synth);

    const beatrix::SamplerParams sampler;
    beatrix::SamplerParams otherPath;
    otherPath.samplePath = "samples/kick.wav";
    CHECK_FALSE(otherPath == sampler);
    CHECK_FALSE(samplerWithGain(-1.0F) == sampler);
    CHECK_FALSE(samplerWithPitch(1.0F) == sampler);
}

TEST_CASE("clamping_keeps_the_waveform")
{
    CHECK(clampedSynth(&beatrix::SynthParams::waveform, beatrix::Waveform::square).waveform ==
          beatrix::Waveform::square);
}
