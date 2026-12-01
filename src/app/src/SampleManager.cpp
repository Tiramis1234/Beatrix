#include <beatrix/gui/SampleManager.h>

#include <array>
#include <cstddef>
#include <memory>
#include <mutex>
#include <utility>
#include <vector>

namespace beatrix
{
namespace
{
const std::shared_ptr<const juce::AudioBuffer<float>> noSample;
} // namespace

SampleManager::SampleManager(ProjectDocument& document, AudioHost& host, SampleLoader& loader)
    : document_(document), host_(host), loader_(loader)
{
    projectChanged(document_.project());
    document_.addListener(this);
}

SampleManager::~SampleManager()
{
    document_.removeListener(this);
    // Drops the loads not yet started and waits for the running one; ~AsyncUpdater cancels a pending update.
    pool_.removeAllJobs(false, -1);
}

void SampleManager::setLoadErrorHandler(LoadErrorHandler handler)
{
    onLoadError_ = std::move(handler);
}

void SampleManager::finishPendingLoads()
{
    {
        std::unique_lock lock(mutex_);
        loadFinished_.wait(lock, [this] { return loadsRunning_ == 0; });
    }
    // The last load may not have triggered the update yet, so the results are applied directly; the update that
    // may still come finds nothing left to apply.
    handleAsyncUpdate();
}

void SampleManager::reloadAll()
{
    // The old samples stay with the host until the new ones are applied, so playback has no gap.
    for (int channel = 0; channel < Project::maxChannels; ++channel)
    {
        const auto& path = paths_.at(static_cast<std::size_t>(channel));
        if (path.isNotEmpty())
        {
            startLoad(channel, path);
        }
    }
}

void SampleManager::projectChanged(const Project& project)
{
    // Channels the project does not have get an empty path, so their samples are cleared.
    std::array<juce::String, Project::maxChannels> paths;
    for (int channel = 0; channel < project.channelCount(); ++channel)
    {
        paths.at(static_cast<std::size_t>(channel)) = project.channel(channel).sampler().samplePath;
    }

    for (int channel = 0; channel < Project::maxChannels; ++channel)
    {
        const auto& path = paths.at(static_cast<std::size_t>(channel));
        auto& current = paths_.at(static_cast<std::size_t>(channel));
        if (path == current)
        {
            continue;
        }

        current = path;
        if (path.isEmpty())
        {
            host_.setSample(channel, noSample);
        }
        else
        {
            startLoad(channel, path);
        }
    }
}

void SampleManager::startLoad(int channel, const juce::String& path)
{
    {
        const std::scoped_lock lock(mutex_);
        ++loadsRunning_;
    }

    const double sampleRate = host_.sampleRate();
    pool_.addJob(
        [this, channel, path, sampleRate]
        {
            Loaded loaded{
                .channel = channel, .path = path, .sampleRate = sampleRate, .result = loader_.load(path, sampleRate)};
            {
                const std::scoped_lock lock(mutex_);
                loaded_.push_back(std::move(loaded));
                --loadsRunning_;
            }
            loadFinished_.notify_all();
            triggerAsyncUpdate();
        });
}

void SampleManager::handleAsyncUpdate()
{
    std::vector<Loaded> finished;
    {
        const std::scoped_lock lock(mutex_);
        finished.swap(loaded_);
    }

    for (auto& item : finished)
    {
        if (item.path != paths_.at(static_cast<std::size_t>(item.channel)) || item.sampleRate != host_.sampleRate())
        {
            continue; // the path or the device rate changed while the file was loading
        }

        host_.setSample(item.channel, item.result.audio);
        if (item.result.audio == nullptr && onLoadError_ != nullptr)
        {
            onLoadError_(item.channel, item.result.error);
        }
    }
}
} // namespace beatrix
