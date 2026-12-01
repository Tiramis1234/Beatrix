#include <beatrix/engine/SampleLoader.h>
#include <beatrix/engine/WavExporter.h>
#include <beatrix/gui/BeatrixLookAndFeel.h>
#include <beatrix/gui/TransportBar.h>
#include <beatrix/gui/WavExportJob.h>
#include <beatrix/model/InstrumentParams.h>
#include <beatrix/model/Project.h>
#include <beatrix/model/ProjectDocument.h>

#include <catch2/catch_test_macros.hpp>
#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_gui_basics/juce_gui_basics.h>

#include <memory>

#include "support/FakeTransport.h"
#include "support/InMemoryFiles.h"

namespace
{
template <typename T>
T& child(juce::Component& parent, const juce::String& id)
{
    auto* component = dynamic_cast<T*>(parent.findChildWithID(id));
    REQUIRE(component != nullptr);
    return *component;
}

void click(juce::Button& button)
{
    REQUIRE(button.onClick != nullptr);
    button.onClick();
}

using Status = beatrix::WavExportJob::Status;

// Waits for the job's thread to finish. Gives up after ten seconds.
Status waitFor(const beatrix::WavExportJob& job)
{
    for (int attempt = 0; attempt < 1000 && job.status() == Status::running; ++attempt)
    {
        juce::Thread::sleep(10);
    }
    return job.status();
}

// A mono sample file at 44.1 kHz: 441 samples (10 ms) at 0.5.
juce::MemoryBlock kickFile()
{
    juce::AudioBuffer<float> audio(1, 441);
    audio.clear();
    juce::FloatVectorOperations::fill(audio.getWritePointer(0), 0.5F, audio.getNumSamples());
    return beatrix::test::wavFile(audio, 44100.0);
}

// Serves kick.wav; any other path fails to load.
beatrix::SampleLoader kickLoader()
{
    return beatrix::SampleLoader(beatrix::test::openerFor({{"kick.wav", kickFile()}}));
}

// Channel 1 plays kick.wav on step 1 at 300 BPM; channel 2 points to a file that does not exist.
beatrix::Project kickProject()
{
    beatrix::Project project;
    project.setTempo(300.0);
    beatrix::SamplerParams kick;
    kick.samplePath = "kick.wav";
    project.channel(0).setSampler(kick);
    project.channel(0).pattern().setStep(0, true);
    beatrix::SamplerParams missing;
    missing.samplePath = "missing.wav";
    project.channel(1).setSampler(missing);
    return project;
}

// Reads an exported file back.
struct Wav
{
    double sampleRate = 0.0;
    juce::AudioBuffer<float> audio;
};

Wav readWav(const juce::File& file)
{
    juce::WavAudioFormat format;
    const std::unique_ptr<juce::AudioFormatReader> reader(
        format.createReaderFor(file.createInputStream().release(), true));
    REQUIRE(reader != nullptr);
    Wav wav;
    wav.sampleRate = reader->sampleRate;
    wav.audio.setSize(static_cast<int>(reader->numChannels), static_cast<int>(reader->lengthInSamples));
    reader->read(&wav.audio, 0, wav.audio.getNumSamples(), 0, true, true);
    return wav;
}

// A directory of its own for the exported file, deleted when the test ends.
struct TargetDirectory
{
    TargetDirectory()
    {
        REQUIRE(directory.createDirectory().wasOk());
    }

    TargetDirectory(const TargetDirectory&) = delete;
    TargetDirectory(TargetDirectory&&) = delete;
    TargetDirectory& operator=(const TargetDirectory&) = delete;
    TargetDirectory& operator=(TargetDirectory&&) = delete;

    ~TargetDirectory()
    {
        directory.deleteRecursively();
    }

    [[nodiscard]] int fileCount() const
    {
        return directory.getNumberOfChildFiles(juce::File::findFiles);
    }

    juce::File directory = juce::File::getSpecialLocation(juce::File::tempDirectory)
                               .getNonexistentChildFile("beatrix-export-test", "", false);
    juce::File target = directory.getChildFile("beat.wav");
};
} // namespace

TEST_CASE("export_wav_button_calls_its_handler")
{
    beatrix::ProjectDocument document;
    beatrix::test::FakeTransport transport;
    beatrix::TransportBar bar(document, transport);
    bar.setSize(1024, 72);
    int calls = 0;
    bar.setExportHandler([&calls] { ++calls; });

    auto& button = child<juce::Button>(bar, "exportWav");
    CHECK(button.getButtonText() == "Export WAV");
    CHECK(button.isVisible());
    CHECK(button.getRight() == 1024 - 16); // right edge, inside the bar's padding, as in the mockup
    CHECK(child<juce::Button>(bar, "audioSettings").getRight() < button.getX());
    // Cream with dark text, unlike the other buttons.
    CHECK(button.findColour(juce::TextButton::buttonColourId) == beatrix::colours::cream);
    CHECK(button.findColour(juce::TextButton::textColourOffId) == beatrix::colours::graphite);

    click(button);

    CHECK(calls == 1);
}

TEST_CASE("export_wav_button_without_a_handler_does_nothing")
{
    beatrix::ProjectDocument document;
    beatrix::test::FakeTransport transport;
    beatrix::TransportBar bar(document, transport);

    click(child<juce::Button>(bar, "exportWav"));

    CHECK_FALSE(transport.isPlaying());
}

TEST_CASE("export_job_writes_the_wav_file")
{
    const TargetDirectory files;
    const auto loader = kickLoader();
    beatrix::WavExportJob job(kickProject(), {.sampleRate = 48000.0, .loops = 1}, loader, files.target);
    job.start();

    REQUIRE(waitFor(job) == Status::succeeded);
    CHECK(job.progress() == 1.0F);
    const auto wav = readWav(files.target);
    CHECK(wav.sampleRate == 48000.0);
    CHECK(wav.audio.getNumSamples() == 38400); // one loop at 300 BPM and 48 kHz, no tail
    // The kick was loaded at 48 kHz, where its 10 ms are 480 samples.
    CHECK(wav.audio.getMagnitude(0, 0, 470) > 0.1F);
    CHECK(wav.audio.getMagnitude(0, 490, 1000) == 0.0F);
    CHECK(files.fileCount() == 1); // no temporary file is left
}

TEST_CASE("export_job_reports_channels_whose_sample_did_not_load")
{
    const TargetDirectory files;
    const auto loader = kickLoader();
    beatrix::WavExportJob job(kickProject(), {.sampleRate = 44100.0, .loops = 1}, loader, files.target);
    job.start();

    // The export still succeeds, with that channel silent.
    REQUIRE(waitFor(job) == Status::succeeded);
    CHECK(job.silentChannels() == juce::StringArray{"Channel 2"});
}

TEST_CASE("cancelled_export_keeps_the_old_file")
{
    const TargetDirectory files;
    REQUIRE(files.target.replaceWithText("old"));
    const auto loader = kickLoader();
    beatrix::WavExportJob job(kickProject(), {.sampleRate = 44100.0, .loops = 4}, loader, files.target);
    job.cancel();
    job.start();

    CHECK(waitFor(job) == Status::cancelled);
    CHECK(files.target.loadFileAsString() == "old");
    CHECK(files.fileCount() == 1);
}

TEST_CASE("export_job_fails_when_the_file_cannot_be_written")
{
    const TargetDirectory files;
    const auto target = files.directory.getChildFile("missing").getChildFile("beat.wav");
    const auto loader = kickLoader();
    beatrix::WavExportJob job(kickProject(), {.sampleRate = 44100.0, .loops = 1}, loader, target);
    job.start();

    CHECK(waitFor(job) == Status::failed);
    CHECK_FALSE(target.exists());
}
