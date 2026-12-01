#include <beatrix/engine/SampleLoader.h>
#include <beatrix/engine/WavExporter.h>
#include <beatrix/gui/BeatrixLookAndFeel.h>
#include <beatrix/gui/ExportWavPanel.h>
#include <beatrix/gui/TransportBar.h>
#include <beatrix/gui/WavExportJob.h>
#include <beatrix/model/InstrumentParams.h>
#include <beatrix/model/Project.h>
#include <beatrix/model/ProjectDocument.h>

#include <catch2/catch_test_macros.hpp>
#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_gui_basics/juce_gui_basics.h>

#include <functional>
#include <memory>
#include <thread>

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

// A loader whose loads wait until the event is signalled, so a test can act while the export has not started.
beatrix::SampleLoader waitingLoader(juce::WaitableEvent& release)
{
    return beatrix::SampleLoader(
        [&release](const juce::String& /*path*/) -> std::unique_ptr<juce::InputStream>
        {
            release.wait(10000);
            return nullptr;
        });
}

// Signals the event after the calling thread has had time to start waiting for something that depends on it.
std::thread releaseLater(juce::WaitableEvent& release)
{
    return std::thread(
        [&release]
        {
            juce::Thread::sleep(50);
            release.signal();
        });
}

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

    click(button);

    CHECK(calls == 1);
}

TEST_CASE("export_wav_button_is_cream_with_dark_text")
{
    beatrix::ProjectDocument document;
    beatrix::test::FakeTransport transport;
    beatrix::TransportBar bar(document, transport);

    // The mockup's one light button.
    const auto& button = child<juce::Button>(bar, "exportWav");
    CHECK(button.findColour(juce::TextButton::buttonColourId) == beatrix::colours::cream);
    CHECK(button.findColour(juce::TextButton::textColourOffId) == beatrix::colours::graphite);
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

namespace
{
// Lets the panel's ~30 Hz timer fire without running the message loop. Gives up after ten seconds.
template <typename Condition>
bool waitForTimer(Condition condition)
{
    for (int attempt = 0; attempt < 1000 && !condition(); ++attempt)
    {
        juce::Thread::sleep(10);
        juce::Timer::callPendingTimersSynchronously();
    }
    return condition();
}

// A file chooser that picks the given file at once; an empty file stands for a closed chooser.
beatrix::ExportWavPanel::FileChooser choose(const juce::File& file)
{
    return [file](const std::function<void(const juce::File&)>& chosen) { chosen(file); };
}

juce::String statusText(beatrix::ExportWavPanel& panel)
{
    return child<juce::Label>(panel, "status").getText();
}

// A visible muted caption at the left margin, on the same line as and to the left of its control.
bool isCaptionOf(beatrix::ExportWavPanel& panel, const juce::String& captionId, const juce::String& controlId)
{
    auto& caption = child<juce::Label>(panel, captionId);
    const auto control = child<juce::Component>(panel, controlId).getBounds();
    return caption.isVisible() && caption.findColour(juce::Label::textColourId) == beatrix::colours::muted &&
           caption.getX() == 16 && caption.getBounds().getCentreY() == control.getCentreY() &&
           caption.getRight() <= control.getX();
}

// Before and after an export: the settings and Export work, Cancel does not.
bool isIdle(beatrix::ExportWavPanel& panel)
{
    return child<juce::ComboBox>(panel, "sampleRate").isEnabled() && child<juce::Slider>(panel, "loops").isEnabled() &&
           child<juce::Button>(panel, "export").isEnabled() && !child<juce::Button>(panel, "cancel").isEnabled();
}

// While an export runs: only Cancel works.
bool isRunning(beatrix::ExportWavPanel& panel)
{
    return !child<juce::ComboBox>(panel, "sampleRate").isEnabled() &&
           !child<juce::Slider>(panel, "loops").isEnabled() && !child<juce::Button>(panel, "export").isEnabled() &&
           child<juce::Button>(panel, "cancel").isEnabled();
}
} // namespace

TEST_CASE("export_panel_defaults_to_44_1_khz_and_4_loops")
{
    beatrix::ProjectDocument document;
    const auto loader = kickLoader();
    beatrix::ExportWavPanel panel(document, loader, choose({}));

    CHECK(child<juce::ComboBox>(panel, "sampleRate").getText() == "44.1 kHz");
    CHECK(child<juce::Slider>(panel, "loops").getValue() == 4.0);
    CHECK(panel.settings().sampleRate == 44100.0);
    CHECK(panel.settings().loops == 4);
    CHECK(isIdle(panel));
}

TEST_CASE("export_panel_lays_out_its_controls")
{
    beatrix::ProjectDocument document;
    const auto loader = kickLoader();
    beatrix::ExportWavPanel panel(document, loader, choose({}));
    const auto bounds = [&panel](const juce::String& id) { return child<juce::Component>(panel, id).getBounds(); };

    CHECK(panel.getWidth() == beatrix::ExportWavPanel::preferredWidth);
    CHECK(panel.getHeight() == beatrix::ExportWavPanel::preferredHeight);
    // Top to bottom: the rate, the loops, the status and the buttons, inside a 16 px margin.
    CHECK(bounds("sampleRate").getY() == 16);
    CHECK(bounds("sampleRate").getBottom() < bounds("loops").getY());
    CHECK(bounds("loops").getBottom() < bounds("status").getY());
    CHECK(bounds("status").getBottom() <= bounds("export").getY());
}

TEST_CASE("export_panel_puts_the_buttons_bottom_right")
{
    beatrix::ProjectDocument document;
    const auto loader = kickLoader();
    beatrix::ExportWavPanel panel(document, loader, choose({}));
    const auto bounds = [&panel](const juce::String& id) { return child<juce::Component>(panel, id).getBounds(); };

    CHECK(bounds("export").getRight() == panel.getWidth() - 16);
    CHECK(bounds("export").getBottom() == panel.getHeight() - 16);
    CHECK(bounds("sampleRate").getX() == bounds("loops").getX());
    CHECK(bounds("sampleRate").getX() > 16); // after the caption
    CHECK(bounds("sampleRate").getRight() == panel.getWidth() - 16);
}

TEST_CASE("export_panel_puts_cancel_left_of_export")
{
    beatrix::ProjectDocument document;
    const auto loader = kickLoader();
    beatrix::ExportWavPanel panel(document, loader, choose({}));
    const auto cancel = child<juce::Component>(panel, "cancel").getBounds();
    const auto exportButton = child<juce::Component>(panel, "export").getBounds();

    CHECK(cancel.getRight() < exportButton.getX());
    CHECK(cancel.getY() == exportButton.getY());
    CHECK(cancel.getWidth() == exportButton.getWidth());
    CHECK(cancel.getHeight() == exportButton.getHeight());
}

TEST_CASE("export_panel_offers_48_khz_and_1_to_16_loops")
{
    beatrix::ProjectDocument document;
    const auto loader = kickLoader();
    beatrix::ExportWavPanel panel(document, loader, choose({}));
    auto& rate = child<juce::ComboBox>(panel, "sampleRate");
    auto& loops = child<juce::Slider>(panel, "loops");

    rate.setSelectedItemIndex(1);
    loops.setValue(2.0);

    CHECK(rate.getNumItems() == 2);
    CHECK(rate.getText() == "48 kHz");
    CHECK(loops.getMinimum() == 1.0);
    CHECK(loops.getMaximum() == 16.0);
    CHECK(panel.settings().sampleRate == 48000.0);
    CHECK(panel.settings().loops == 2);
}

TEST_CASE("export_panel_exports_to_the_chosen_file")
{
    const TargetDirectory files;
    beatrix::ProjectDocument document(kickProject());
    const auto loader = kickLoader();
    beatrix::ExportWavPanel panel(document, loader, choose(files.target));
    panel.setSize(420, 220);
    child<juce::ComboBox>(panel, "sampleRate").setSelectedItemIndex(1);
    child<juce::Slider>(panel, "loops").setValue(1.0);

    click(child<juce::Button>(panel, "export"));
    CHECK(isRunning(panel)); // while it runs, the settings are locked and only Cancel works

    REQUIRE(waitForTimer([&panel] { return statusText(panel).startsWith("Exported"); }));
    CHECK(statusText(panel) == "Exported beat.wav. Silent, the sample did not load: Channel 2.");
    CHECK(readWav(files.target).sampleRate == 48000.0);
    CHECK(isIdle(panel));
    CHECK(panel.progress() == 1.0);
}

TEST_CASE("export_panel_names_the_file_without_warnings_when_all_samples_load")
{
    const TargetDirectory files;
    auto project = kickProject();
    project.channel(1).setSampler({});
    beatrix::ProjectDocument document(project);
    const auto loader = kickLoader();
    beatrix::ExportWavPanel panel(document, loader, choose(files.target));
    child<juce::Slider>(panel, "loops").setValue(1.0);

    click(child<juce::Button>(panel, "export"));

    REQUIRE(waitForTimer([&panel] { return statusText(panel).startsWith("Exported"); }));
    CHECK(statusText(panel) == "Exported beat.wav.");
}

TEST_CASE("closing_the_file_chooser_does_not_export")
{
    beatrix::ProjectDocument document(kickProject());
    const auto loader = kickLoader();
    beatrix::ExportWavPanel panel(document, loader, choose({}));

    click(child<juce::Button>(panel, "export"));

    CHECK(isIdle(panel));
    CHECK(statusText(panel).isEmpty());
}

TEST_CASE("cancel_button_stops_the_export")
{
    const TargetDirectory files;
    // The loader waits until the test has pressed Cancel, so the export cannot finish first.
    juce::WaitableEvent cancelPressed{true}; // stays signalled for both sampler channels
    const beatrix::SampleLoader loader(
        [&cancelPressed](const juce::String& /*path*/) -> std::unique_ptr<juce::InputStream>
        {
            cancelPressed.wait(10000);
            return nullptr;
        });
    beatrix::ProjectDocument document(kickProject());
    beatrix::ExportWavPanel panel(document, loader, choose(files.target));

    click(child<juce::Button>(panel, "export"));
    REQUIRE(isRunning(panel));
    click(child<juce::Button>(panel, "cancel"));
    cancelPressed.signal();

    REQUIRE(waitForTimer([&panel] { return statusText(panel).isNotEmpty(); }));
    CHECK(statusText(panel) == "Export cancelled.");
    CHECK_FALSE(files.target.exists());
    CHECK(isIdle(panel));
}

TEST_CASE("export_panel_reports_a_file_it_could_not_write")
{
    const TargetDirectory files;
    beatrix::ProjectDocument document(kickProject());
    const auto loader = kickLoader();
    beatrix::ExportWavPanel panel(document, loader,
                                  choose(files.directory.getChildFile("missing").getChildFile("beat.wav")));
    child<juce::Slider>(panel, "loops").setValue(1.0);

    click(child<juce::Button>(panel, "export"));

    REQUIRE(waitForTimer([&panel] { return statusText(panel).isNotEmpty(); }));
    CHECK(statusText(panel) == "Could not write beat.wav.");
}

TEST_CASE("file_chosen_after_the_panel_closed_is_ignored")
{
    // A real file chooser is asynchronous: the dialog can be closed while it is still open.
    const TargetDirectory files;
    beatrix::ProjectDocument document(kickProject());
    const auto loader = kickLoader();
    std::function<void(const juce::File&)> pending;
    auto panel = std::make_unique<beatrix::ExportWavPanel>(
        document, loader, [&pending](const std::function<void(const juce::File&)>& chosen) { pending = chosen; });
    click(child<juce::Button>(*panel, "export"));
    REQUIRE(pending != nullptr);

    panel.reset();
    pending(files.target);

    CHECK_FALSE(files.target.exists());
}

TEST_CASE("destroying_a_running_job_cancels_it")
{
    const TargetDirectory files;
    juce::WaitableEvent release{true};
    const auto loader = waitingLoader(release);
    auto job =
        std::make_unique<beatrix::WavExportJob>(kickProject(), beatrix::WavExportSettings{}, loader, files.target);
    job->start();
    auto releaser = releaseLater(release);

    job.reset(); // waits for the thread, which sees the cancel before it renders anything
    releaser.join();

    CHECK_FALSE(files.target.exists());
    CHECK(files.fileCount() == 0);
}

TEST_CASE("closing_the_panel_cancels_a_running_export")
{
    const TargetDirectory files;
    juce::WaitableEvent release{true};
    const auto loader = waitingLoader(release);
    beatrix::ProjectDocument document(kickProject());
    auto panel = std::make_unique<beatrix::ExportWavPanel>(document, loader, choose(files.target));
    click(child<juce::Button>(*panel, "export"));
    auto releaser = releaseLater(release);

    panel.reset();
    releaser.join();

    CHECK_FALSE(files.target.exists());
    CHECK(files.fileCount() == 0);
}

TEST_CASE("export_panel_labels_its_settings")
{
    beatrix::ProjectDocument document;
    const auto loader = kickLoader();
    beatrix::ExportWavPanel panel(document, loader, choose({}));

    CHECK(child<juce::Label>(panel, "sampleRateCaption").getText() == "Sample rate");
    CHECK(child<juce::Label>(panel, "loopsCaption").getText() == "Loops");
    CHECK(isCaptionOf(panel, "sampleRateCaption", "sampleRate"));
    CHECK(isCaptionOf(panel, "loopsCaption", "loops"));
}

TEST_CASE("export_panel_shows_a_progress_bar_and_a_cream_export_button")
{
    beatrix::ProjectDocument document;
    const auto loader = kickLoader();
    beatrix::ExportWavPanel panel(document, loader, choose({}));
    const auto& bar = child<juce::Component>(panel, "progress");
    const auto& exportButton = child<juce::Button>(panel, "export");

    CHECK(bar.isVisible());
    CHECK(bar.getX() == 16);
    CHECK(bar.getRight() == panel.getWidth() - 16);
    CHECK(bar.getY() > child<juce::Component>(panel, "loops").getBottom());
    CHECK(bar.getBottom() <= child<juce::Component>(panel, "status").getY());
    CHECK(bar.getHeight() > 0);
    CHECK(exportButton.findColour(juce::TextButton::buttonColourId) == beatrix::colours::cream);
    CHECK(exportButton.findColour(juce::TextButton::textColourOffId) == beatrix::colours::graphite);
}

TEST_CASE("a_new_export_clears_the_last_result")
{
    const TargetDirectory files;
    beatrix::ProjectDocument document(kickProject());
    const auto loader = kickLoader();
    juce::File next = files.directory.getChildFile("missing").getChildFile("beat.wav");
    beatrix::ExportWavPanel panel(document, loader,
                                  [&next](const std::function<void(const juce::File&)>& chosen) { chosen(next); });
    child<juce::Slider>(panel, "loops").setValue(1.0);
    click(child<juce::Button>(panel, "export"));
    REQUIRE(waitForTimer([&panel] { return statusText(panel).isNotEmpty(); }));

    next = files.target;
    click(child<juce::Button>(panel, "export"));

    CHECK(statusText(panel).isEmpty());
    CHECK(panel.progress() == 0.0);
    REQUIRE(waitForTimer([&panel] { return statusText(panel).isNotEmpty(); }));
    CHECK(statusText(panel).startsWith("Exported"));
}
