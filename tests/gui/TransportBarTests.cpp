#include <beatrix/engine/Engine.h>
#include <beatrix/gui/BeatrixLookAndFeel.h>
#include <beatrix/gui/LevelMeter.h>
#include <beatrix/gui/LevelMonitor.h>
#include <beatrix/gui/TransportBar.h>
#include <beatrix/model/Project.h>
#include <beatrix/model/ProjectDocument.h>

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include <memory>

#include "../unit/support/FakeInstrument.h"
#include "support/FakeTransport.h"

namespace
{
template <typename T>
T& child(juce::Component& parent, const juce::String& id)
{
    auto* component = dynamic_cast<T*>(parent.findChildWithID(id));
    REQUIRE(component != nullptr);
    return *component;
}

// Lets the bar's ~30 Hz timer fire without running the message loop. Gives up after a second.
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

void click(juce::Button& button)
{
    REQUIRE(button.onClick != nullptr);
    button.onClick();
}
} // namespace

TEST_CASE("play_button_starts_the_transport")
{
    beatrix::ProjectDocument document;
    beatrix::test::FakeTransport transport;
    beatrix::TransportBar bar(document, transport);

    auto& play = child<juce::Button>(bar, "play");
    CHECK_FALSE(play.getToggleState());

    click(play);

    CHECK(transport.playCalls == 1);
    CHECK(transport.isPlaying());
    CHECK(play.getToggleState()); // pink while playing
}

TEST_CASE("stop_button_stops_and_counter_shows_step_one")
{
    beatrix::ProjectDocument document;
    beatrix::test::FakeTransport transport;
    beatrix::TransportBar bar(document, transport);
    auto& play = child<juce::Button>(bar, "play");
    auto& counter = child<juce::Label>(bar, "stepCounter");

    transport.step = 5;
    click(play);
    REQUIRE(counter.getText() == "06 / 16");

    click(child<juce::Button>(bar, "stop"));

    CHECK(transport.stopCalls == 1);
    CHECK_FALSE(transport.isPlaying());
    CHECK_FALSE(play.getToggleState());
    CHECK(counter.getText() == "01 / 16");
}

TEST_CASE("plus_and_minus_change_tempo_by_a_tenth")
{
    beatrix::ProjectDocument document; // default tempo 120 BPM
    beatrix::test::FakeTransport transport;
    beatrix::TransportBar bar(document, transport);
    auto& tempo = child<juce::Label>(bar, "tempo");
    REQUIRE(tempo.getText() == "120.0");

    click(child<juce::Button>(bar, "tempoUp"));
    CHECK(document.project().tempo() == Catch::Approx(120.1));
    CHECK(tempo.getText() == "120.1");

    click(child<juce::Button>(bar, "tempoDown"));
    click(child<juce::Button>(bar, "tempoDown"));
    CHECK(document.project().tempo() == Catch::Approx(119.9));
    CHECK(tempo.getText() == "119.9");
}

TEST_CASE("tempo_field_is_limited_to_40_and_300_bpm")
{
    beatrix::ProjectDocument document;
    beatrix::test::FakeTransport transport;
    beatrix::TransportBar bar(document, transport);
    auto& tempo = child<juce::Label>(bar, "tempo");
    CHECK(tempo.isEditable());

    tempo.setText("128.04", juce::sendNotificationSync);
    CHECK(document.project().tempo() == Catch::Approx(128.0));
    CHECK(tempo.getText() == "128.0");

    tempo.setText("500", juce::sendNotificationSync);
    CHECK(document.project().tempo() == Catch::Approx(300.0));
    CHECK(tempo.getText() == "300.0");
    click(child<juce::Button>(bar, "tempoUp"));
    CHECK(document.project().tempo() == Catch::Approx(300.0));

    tempo.setText("10", juce::sendNotificationSync);
    CHECK(document.project().tempo() == Catch::Approx(40.0));
    CHECK(tempo.getText() == "40.0");
    click(child<juce::Button>(bar, "tempoDown"));
    CHECK(document.project().tempo() == Catch::Approx(40.0));

    tempo.setText("fast", juce::sendNotificationSync); // not a number: keeps the tempo
    CHECK(document.project().tempo() == Catch::Approx(40.0));
    CHECK(tempo.getText() == "40.0");
}

TEST_CASE("counter_shows_the_playhead_step")
{
    beatrix::ProjectDocument document;
    beatrix::test::FakeTransport transport;
    beatrix::TransportBar bar(document, transport);
    auto& counter = child<juce::Label>(bar, "stepCounter");
    auto& play = child<juce::Button>(bar, "play");
    REQUIRE(counter.getText() == "01 / 16");

    // The transport moves on its own (the engine plays); the bar polls it.
    transport.playing = true;
    transport.step = 6;
    CHECK(waitForTimer([&] { return counter.getText() == "07 / 16"; }));
    CHECK(play.getToggleState());

    transport.step = 15;
    CHECK(waitForTimer([&] { return counter.getText() == "16 / 16"; }));

    transport.playing = false;
    transport.step = -1;
    CHECK(waitForTimer([&] { return counter.getText() == "01 / 16"; }));
    CHECK_FALSE(play.getToggleState());
}

TEST_CASE("tempo_editor_stays_open_while_the_timer_fires")
{
    beatrix::ProjectDocument document;
    beatrix::test::FakeTransport transport;
    beatrix::TransportBar bar(document, transport);
    auto& tempo = child<juce::Label>(bar, "tempo");
    auto& counter = child<juce::Label>(bar, "stepCounter");

    tempo.showEditor();
    REQUIRE(tempo.isBeingEdited());

    // The counter changing proves that the timer fired.
    transport.step = 6;
    REQUIRE(waitForTimer([&] { return counter.getText() == "07 / 16"; }));

    CHECK(tempo.isBeingEdited());
}

TEST_CASE("tempo_typed_in_the_editor_sets_the_tempo")
{
    beatrix::ProjectDocument document;
    beatrix::test::FakeTransport transport;
    beatrix::TransportBar bar(document, transport);
    auto& tempo = child<juce::Label>(bar, "tempo");
    auto& counter = child<juce::Label>(bar, "stepCounter");

    tempo.showEditor();
    auto* editor = tempo.getCurrentTextEditor();
    REQUIRE(editor != nullptr);
    editor->setText("128.5", false);

    // The counter changing proves that the timer fired while the user was typing.
    transport.step = 6;
    REQUIRE(waitForTimer([&] { return counter.getText() == "07 / 16"; }));

    tempo.hideEditor(false); // confirms, like losing focus

    CHECK(document.project().tempo() == Catch::Approx(128.5));
    CHECK(tempo.getText() == "128.5");
}

TEST_CASE("tempo_field_shows_tempo_changes_from_outside_the_editor")
{
    beatrix::ProjectDocument document;
    beatrix::test::FakeTransport transport;
    beatrix::TransportBar bar(document, transport);
    auto& tempo = child<juce::Label>(bar, "tempo");
    REQUIRE(tempo.getText() == "120.0");

    document.modify([](beatrix::Project& project) { project.setTempo(90.0); });

    CHECK(waitForTimer([&] { return tempo.getText() == "90.0"; }));
}

TEST_CASE("audio_settings_button_calls_its_handler")
{
    beatrix::ProjectDocument document;
    beatrix::test::FakeTransport transport;
    beatrix::TransportBar bar(document, transport);
    bar.setSize(1024, 72);
    int calls = 0;
    bar.setAudioSettingsHandler([&calls] { ++calls; });

    auto& button = child<juce::Button>(bar, "audioSettings");
    CHECK(button.getButtonText() == "Audio settings");
    CHECK(button.isVisible());
    CHECK(bar.getLocalBounds().contains(button.getBounds()));
    CHECK(button.getRight() + 8 ==
          child<juce::Button>(bar, "exportWav").getX()); // left of Export WAV, as in the mockup

    click(button);

    CHECK(calls == 1);
}

TEST_CASE("audio_settings_button_without_a_handler_does_nothing")
{
    beatrix::ProjectDocument document;
    beatrix::test::FakeTransport transport;
    beatrix::TransportBar bar(document, transport);

    click(child<juce::Button>(bar, "audioSettings"));

    CHECK_FALSE(transport.isPlaying());
}

namespace
{
using beatrix::test::FakeInstrument;

// A bar over a playing engine with fake instruments, and a monitor that reads the engine's peaks.
struct MeterBarFixture
{
    MeterBarFixture()
    {
        engine.prepare(48000.0, 512);
        engine.setInstrument(0, std::make_unique<FakeInstrument>(0.5F));
        engine.setProject(document.project());
        engine.play();
        bar.setSize(1024, 72);
        bar.setLevelMonitor(monitor);
    }

    void renderAndPoll()
    {
        juce::AudioBuffer<float> buffer(2, 512);
        engine.render(buffer, 512);
        monitor.poll();
    }

    beatrix::ProjectDocument document;
    beatrix::test::FakeTransport transport;
    beatrix::Engine engine;
    beatrix::LevelMonitor monitor{engine};
    beatrix::TransportBar bar{document, transport};
};

juce::Component& clipLampOf(beatrix::TransportBar& bar)
{
    auto* lamp = bar.masterMeter().findChildWithID("clip");
    REQUIRE(lamp != nullptr);
    return *lamp;
}
} // namespace

TEST_CASE("master_meter_sits_between_the_tempo_and_the_audio_settings")
{
    beatrix::ProjectDocument document;
    beatrix::test::FakeTransport transport;
    beatrix::TransportBar bar(document, transport);
    bar.setSize(1024, 72);
    auto& meter = bar.masterMeter();
    auto& caption = child<juce::Label>(bar, "masterCaption");

    CHECK(meter.isVisible());
    CHECK(bar.getLocalBounds().contains(meter.getBounds()));
    CHECK(meter.getX() > child<juce::Button>(bar, "tempoUp").getRight());
    CHECK(caption.getX() >= meter.getRight());
    CHECK(child<juce::Button>(bar, "audioSettings").getX() >= caption.getRight());
    CHECK(caption.getText() == "MASTER");
    CHECK(meter.getWidth() > meter.getHeight()); // horizontal bars
    CHECK(clipLampOf(bar).isVisible());
}

TEST_CASE("master_meter_is_pink")
{
    beatrix::ProjectDocument document;
    beatrix::test::FakeTransport transport;
    beatrix::TransportBar bar(document, transport);
    bar.setSize(1024, 72);
    auto& meter = bar.masterMeter();
    meter.setPeak({.left = 1.0F, .right = 1.0F});

    const auto image = meter.createComponentSnapshot(meter.getLocalBounds(), false, 1.0F);
    const auto bounds = meter.barBounds(0);

    CHECK(image.getPixelAt(bounds.getX() + 1, bounds.getCentreY()) == beatrix::colours::accent);
}

TEST_CASE("master_meter_shows_the_master_peak")
{
    MeterBarFixture fixture;

    fixture.renderAndPoll();

    CHECK(fixture.bar.masterMeter().level(0) > 0.0F);
    CHECK(fixture.bar.masterMeter().level(1) > 0.0F);
}

TEST_CASE("the_clip_lamp_lights_when_the_master_clips_and_a_click_resets_it")
{
    MeterBarFixture fixture;
    fixture.document.modify([](beatrix::Project& project) { project.setMaster({6.0F, 0.0F, false, false}); });
    fixture.engine.setProject(fixture.document.project());
    fixture.engine.setInstrument(1, std::make_unique<FakeInstrument>(0.75F));
    fixture.renderAndPoll();
    REQUIRE(fixture.bar.masterMeter().clipped());

    auto* lamp = dynamic_cast<juce::Button*>(&clipLampOf(fixture.bar));
    REQUIRE(lamp != nullptr);
    lamp->onClick();

    CHECK_FALSE(fixture.bar.masterMeter().clipped());
    CHECK_FALSE(fixture.engine.masterClipped());
}

TEST_CASE("clicking_the_clip_lamp_without_a_monitor_only_clears_the_lamp")
{
    beatrix::ProjectDocument document;
    beatrix::test::FakeTransport transport;
    beatrix::TransportBar bar(document, transport);
    bar.masterMeter().setClipped(true);

    auto* lamp = dynamic_cast<juce::Button*>(&clipLampOf(bar));
    REQUIRE(lamp != nullptr);
    lamp->onClick();

    CHECK_FALSE(bar.masterMeter().clipped());
}

TEST_CASE("a_transport_bar_that_is_gone_stops_listening")
{
    beatrix::ProjectDocument document;
    beatrix::test::FakeTransport transport;
    beatrix::Engine engine;
    beatrix::LevelMonitor monitor(engine);
    {
        beatrix::TransportBar bar(document, transport);
        bar.setLevelMonitor(monitor);
        monitor.poll();
    }

    monitor.poll(); // would call the destroyed bar if it were still registered

    SUCCEED();
}

namespace
{
// A path only: the tests never touch the file.
juce::File savedProject()
{
    return juce::File::getSpecialLocation(juce::File::tempDirectory).getChildFile("songs").getChildFile("my song.btx");
}
} // namespace

TEST_CASE("file_name_is_untitled_by_default")
{
    beatrix::ProjectDocument document;
    beatrix::test::FakeTransport transport;
    beatrix::TransportBar bar(document, transport);
    bar.setSize(1024, 72);
    auto& label = child<juce::Label>(bar, "projectFileName");

    CHECK(bar.projectFileName() == "untitled.btx");
    CHECK(label.getText() == "untitled.btx");
    CHECK(label.getTooltip().isEmpty());
    // As in the mockup: grey monospace, left of the Stop button where the logo will sit.
    CHECK(label.getFont().getTypefaceName() == beatrix::BeatrixLookAndFeel::monoFontName);
    CHECK(label.getFont().getHeight() == 12.0F);
    CHECK_FALSE(label.getFont().isBold());
    CHECK(label.findColour(juce::Label::textColourId) == beatrix::colours::muted);
    CHECK(label.isVisible());
    CHECK(label.getWidth() > 0);
    CHECK(child<juce::Button>(bar, "stop").getX() == label.getRight() + 16);
    CHECK(child<juce::Button>(bar, "tempoUp").getRight() + 16 == bar.masterMeter().getX());

    // A narrow bar gives the name only the space the controls leave; a wide one its full 160 px.
    CHECK(label.getWidth() < 160);
    bar.setSize(1600, 72);
    CHECK(label.getWidth() == 160);
}

TEST_CASE("file_name_shows_the_saved_file")
{
    beatrix::ProjectDocument document;
    beatrix::test::FakeTransport transport;
    beatrix::TransportBar bar(document, transport);

    bar.setProjectFileName(savedProject());
    CHECK(bar.projectFileName() == "my song.btx");

    bar.setProjectFileName(juce::File());
    CHECK(bar.projectFileName() == "untitled.btx");
    CHECK(child<juce::Label>(bar, "projectFileName").getTooltip().isEmpty());
}

TEST_CASE("full_path_is_the_tooltip")
{
    beatrix::ProjectDocument document;
    beatrix::test::FakeTransport transport;
    beatrix::TransportBar bar(document, transport);

    bar.setProjectFileName(savedProject());

    CHECK(child<juce::Label>(bar, "projectFileName").getTooltip() == savedProject().getFullPathName());
}
