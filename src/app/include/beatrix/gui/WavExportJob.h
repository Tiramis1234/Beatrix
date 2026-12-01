#pragma once

#include <beatrix/engine/SampleLoader.h>
#include <beatrix/engine/WavExporter.h>
#include <beatrix/model/Project.h>

#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_core/juce_core.h>

#include <atomic>
#include <cstdint>
#include <memory>
#include <mutex>
#include <vector>

namespace beatrix
{
// Exports a project to a WAV file on a background thread. The samples of the sampler channels are loaded at the
// export rate; the file is written next to the target and replaces it only when the export succeeds, so a cancelled or
// failed export leaves an existing file as it was. Every function is called from the message thread; the loader must
// be safe to use from another thread and outlive the job.
class WavExportJob final : private juce::Thread
{
public:
    enum class Status : std::uint8_t
    {
        running,
        succeeded,
        cancelled,
        failed
    };

    WavExportJob(Project project, WavExportSettings settings, const SampleLoader& loader, juce::File target);
    WavExportJob(const WavExportJob&) = delete;
    WavExportJob& operator=(const WavExportJob&) = delete;
    WavExportJob(WavExportJob&&) = delete;
    WavExportJob& operator=(WavExportJob&&) = delete;
    ~WavExportJob() override; // cancels and waits for the thread

    // Call once. The status is running until the thread has finished.
    void start();
    // Stops the export at its next block, or before it starts.
    void cancel();
    [[nodiscard]] Status status() const;
    [[nodiscard]] float progress() const; // 0..1; 1 once the export succeeded
    // The names of the sampler channels whose sample did not load; they are silent in the file.
    [[nodiscard]] juce::StringArray silentChannels() const;

private:
    void run() override;
    std::vector<std::shared_ptr<const juce::AudioBuffer<float>>> loadSamples();
    bool exportToTemporaryFile();
    bool writeWav(const juce::File& file);

    Project project_;
    WavExportSettings settings_;
    const SampleLoader& loader_;
    juce::File target_;
    std::atomic<Status> status_{Status::running};
    std::atomic<float> progress_{0.0F};
    std::atomic<bool> cancelled_{false};
    mutable std::mutex mutex_; // guards silentChannels_, which the thread writes
    std::vector<juce::String> silentChannels_;

    JUCE_LEAK_DETECTOR(WavExportJob)
};
} // namespace beatrix
