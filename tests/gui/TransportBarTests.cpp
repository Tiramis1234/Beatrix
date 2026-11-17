#include <beatrix/gui/TransportBar.h>
#include <beatrix/model/ProjectDocument.h>

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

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
    CHECK(button.getRight() == 1024 - 16); // right edge, inside the bar's padding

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
