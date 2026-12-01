#include <beatrix/gui/WavExportJob.h>
#include <beatrix/model/InstrumentParams.h>

#include <cstddef>
#include <memory>
#include <utility>
#include <vector>

namespace beatrix
{
WavExportJob::WavExportJob(Project project, WavExportSettings settings, const SampleLoader& loader, juce::File target)
    : juce::Thread("WAV export"), project_(std::move(project)), settings_(settings), loader_(loader),
      target_(std::move(target))
{
}

WavExportJob::~WavExportJob()
{
    // The export checks threadShouldExit() after every block, so this stops it and waits.
    stopThread(-1);
}

void WavExportJob::start()
{
    startThread();
}

void WavExportJob::cancel()
{
    cancelled_ = true;
}

WavExportJob::Status WavExportJob::status() const
{
    return status_;
}

float WavExportJob::progress() const
{
    return progress_;
}

juce::StringArray WavExportJob::silentChannels() const
{
    const std::scoped_lock lock(mutex_);
    return {silentChannels_.data(), static_cast<int>(silentChannels_.size())};
}

void WavExportJob::run()
{
    if (exportToTemporaryFile())
    {
        status_ = Status::succeeded; // the exporter's last progress was 1
    }
    else
    {
        status_ = cancelled_ ? Status::cancelled : Status::failed;
    }
}

// Loads the samples at the export rate. A sampler channel whose file does not load stays silent and is reported.
std::vector<std::shared_ptr<const juce::AudioBuffer<float>>> WavExportJob::loadSamples()
{
    std::vector<std::shared_ptr<const juce::AudioBuffer<float>>> samples(Project::maxChannels);
    for (int channel = 0; channel < project_.channelCount(); ++channel)
    {
        const auto& source = project_.channel(channel);
        const auto& path = source.sampler().samplePath;
        if (source.instrument() != InstrumentType::sampler || path.isEmpty())
        {
            continue;
        }
        auto loaded = loader_.load(path, settings_.sampleRate);
        if (loaded.audio == nullptr)
        {
            const std::scoped_lock lock(mutex_);
            silentChannels_.push_back(source.name());
        }
        samples.at(static_cast<std::size_t>(channel)) = std::move(loaded.audio);
    }
    return samples;
}

// Writes next to the target and replaces it only when the whole export succeeded, so a cancelled or failed export
// leaves an existing file as it was.
bool WavExportJob::exportToTemporaryFile()
{
    const juce::TemporaryFile temporary(target_);
    return writeWav(temporary.getFile()) && temporary.overwriteTargetFileWithTemporary();
}

// Renders the export into the file and closes it, so it can be moved.
bool WavExportJob::writeWav(const juce::File& file)
{
    const auto out = file.createOutputStream();
    if (out == nullptr)
    {
        return false;
    }
    WavExporter exporter(project_, loadSamples(), settings_);
    const bool rendered = exporter.run(*out,
                                       [this](float progress)
                                       {
                                           progress_ = progress;
                                           return !cancelled_ && !threadShouldExit();
                                       });
    out->flush();
    return rendered && out->getStatus().wasOk();
}
} // namespace beatrix
