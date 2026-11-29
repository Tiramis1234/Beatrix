#include <beatrix/engine/Engine.h>
#include <beatrix/gui/LevelMonitor.h>
#include <beatrix/model/MixerTrack.h>
#include <beatrix/model/Project.h>

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>
#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_events/juce_events.h>

#include <cmath>
#include <memory>
#include <vector>

#include "../unit/support/FakeInstrument.h"

namespace
{
using beatrix::LevelMonitor;
using beatrix::Levels;
using beatrix::test::FakeInstrument;

constexpr int blockSize = 512;

// A channel at the centre gets cos(pi / 4) in both channels: the constant-power pan law, about -3 dB.
const float centreGain = std::cos(juce::MathConstants<float>::pi / 4.0F);

// Remembers what the monitor reported.
class Recorder final : public LevelMonitor::Listener
{
public:
    void levelsChanged(const Levels& levels) override
    {
        seen.push_back(levels);
    }

    std::vector<Levels> seen;
};

// A playing engine with fake instruments on channels 0 and 1 that has rendered one block.
struct MonitorFixture
{
    explicit MonitorFixture(float master = 0.0F)
    {
        engine.prepare(48000.0, blockSize);
        engine.setInstrument(0, std::make_unique<FakeInstrument>(0.5F));
        engine.setInstrument(1, std::make_unique<FakeInstrument>(0.25F));
        beatrix::Project project;
        beatrix::MixerTrack masterTrack;
        masterTrack.volumeDb = master;
        project.setMaster(masterTrack);
        engine.setProject(project);
        engine.play();
        render();
    }

    void render()
    {
        juce::AudioBuffer<float> buffer(2, blockSize);
        engine.render(buffer, blockSize);
    }

    beatrix::Engine engine;
    LevelMonitor monitor{engine};
};

// Lets the monitor's ~30 Hz timer fire without running the message loop. Gives up after a second.
template <typename Condition>
bool waitForTimer(Condition condition)
{
    for (int attempt = 0; attempt < 100 && !condition(); ++attempt)
    {
        juce::Thread::sleep(10);
        juce::Timer::callPendingTimersSynchronously();
    }
    return condition();
}
} // namespace

TEST_CASE("poll_reports_the_peak_of_every_track_and_the_master")
{
    MonitorFixture fixture;
    Recorder recorder;
    fixture.monitor.addListener(&recorder);

    fixture.monitor.poll();

    REQUIRE(recorder.seen.size() == 1);
    const auto& levels = recorder.seen.front();
    CHECK(levels.tracks.at(0).left == Catch::Approx(0.5F * centreGain).margin(1e-5));
    CHECK(levels.tracks.at(1).right == Catch::Approx(0.25F * centreGain).margin(1e-5));
    CHECK(levels.tracks.at(2).left == 0.0F); // no instrument
    CHECK(levels.master.left == Catch::Approx(0.75F * centreGain).margin(1e-5));
    CHECK_FALSE(levels.masterClipped);
}

TEST_CASE("every_listener_gets_the_same_peaks_from_one_read")
{
    MonitorFixture fixture;
    Recorder first;
    Recorder second;
    fixture.monitor.addListener(&first);
    fixture.monitor.addListener(&second);

    fixture.monitor.poll();

    REQUIRE(first.seen.size() == 1);
    REQUIRE(second.seen.size() == 1);
    CHECK(first.seen.front().master.left > 0.1F);
    CHECK(second.seen.front().master.left == first.seen.front().master.left);
}

TEST_CASE("each_poll_reports_only_what_was_rendered_since_the_last_one")
{
    MonitorFixture fixture;
    Recorder recorder;
    fixture.monitor.addListener(&recorder);

    fixture.monitor.poll();
    fixture.monitor.poll();

    REQUIRE(recorder.seen.size() == 2);
    CHECK(recorder.seen.at(0).master.left > 0.1F);
    CHECK(recorder.seen.at(1).master.left == 0.0F);
    CHECK(recorder.seen.at(1).tracks.at(0).left == 0.0F);
}

TEST_CASE("poll_reports_a_clipping_master_until_it_is_reset")
{
    MonitorFixture fixture(6.0F); // 0.75 * cos(pi / 4) * 2 is above 1.0
    Recorder recorder;
    fixture.monitor.addListener(&recorder);

    fixture.monitor.poll();
    fixture.monitor.poll(); // nothing was rendered, but the clip stays latched

    REQUIRE(recorder.seen.size() == 2);
    CHECK(recorder.seen.at(0).masterClipped);
    CHECK(recorder.seen.at(1).masterClipped);
}

TEST_CASE("resetting_the_clip_clears_the_engine_and_tells_the_listeners_at_once")
{
    MonitorFixture fixture(6.0F);
    Recorder recorder;
    fixture.monitor.addListener(&recorder);
    REQUIRE(fixture.engine.masterClipped());

    fixture.monitor.resetMasterClip();

    CHECK_FALSE(fixture.engine.masterClipped());
    REQUIRE(recorder.seen.size() == 1);
    CHECK_FALSE(recorder.seen.front().masterClipped);
}

TEST_CASE("a_removed_listener_hears_nothing")
{
    MonitorFixture fixture;
    Recorder recorder;
    fixture.monitor.addListener(&recorder);
    fixture.monitor.removeListener(&recorder);

    fixture.monitor.poll();

    CHECK(recorder.seen.empty());
}

TEST_CASE("the_monitor_polls_on_its_own_timer")
{
    MonitorFixture fixture;
    Recorder recorder;
    fixture.monitor.addListener(&recorder);

    const bool polled = waitForTimer([&recorder] { return !recorder.seen.empty(); });

    CHECK(polled);
}
