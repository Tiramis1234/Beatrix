#pragma once

#include <beatrix/engine/SampleLoader.h>
#include <beatrix/gui/AudioHost.h>
#include <beatrix/model/Project.h>
#include <beatrix/model/ProjectDocument.h>

#include <juce_core/juce_core.h>
#include <juce_events/juce_events.h>

#include <array>
#include <condition_variable>
#include <functional>
#include <mutex>
#include <vector>

namespace beatrix
{
// Keeps every channel's sampler playing the file its samplePath names. When a path changes it loads the file with
// the SampleLoader on a background thread, at the host's sample rate, and hands the result to the host on the message
// thread. A result is used only while the path is still the channel's; an empty path clears the sample right away.
// A failed load leaves the channel silent and calls the load error handler. Message thread only, like ProjectDocument.
class SampleManager final : private ProjectDocument::Listener, private juce::AsyncUpdater
{
public:
    SampleManager(ProjectDocument& document, AudioHost& host, SampleLoader& loader);

    SampleManager(const SampleManager&) = delete;
    SampleManager& operator=(const SampleManager&) = delete;
    SampleManager(SampleManager&&) = delete;
    SampleManager& operator=(SampleManager&&) = delete;
    ~SampleManager() override; // waits for a running load; loads not yet started are dropped

    using LoadErrorHandler = std::function<void(int channelIndex, const juce::String& error)>;

    // Called on the message thread with the channel and the loader's message; an empty handler ignores errors.
    void setLoadErrorHandler(LoadErrorHandler handler);

    // Waits for every requested load and applies the results now instead of on the next message loop turn.
    void finishPendingLoads();

    // Loads every non-empty sample path again at AudioHost::sampleRate(), after the device rate changed. The old
    // samples keep playing until the new ones arrive; a failed reload is silent and reported like a failed load.
    void reloadAll();

private:
    struct Loaded
    {
        int channel;
        juce::String path;
        double sampleRate;
        SampleLoadResult result;
    };

    void projectChanged(const Project& project) override;
    void handleAsyncUpdate() override;
    void startLoad(int channel, const juce::String& path);

    ProjectDocument& document_;
    AudioHost& host_;
    SampleLoader& loader_;
    LoadErrorHandler onLoadError_;
    std::array<juce::String, Project::maxChannels> paths_; // the path each channel's sample comes from

    std::mutex mutex_; // guards the members below, which the loading thread writes
    std::condition_variable loadFinished_;
    int loadsRunning_ = 0;
    std::vector<Loaded> loaded_;

    // Declared last, so it is destroyed first, while everything a running load uses still exists.
    juce::ThreadPool pool_{1};

    JUCE_LEAK_DETECTOR(SampleManager)
};
} // namespace beatrix
