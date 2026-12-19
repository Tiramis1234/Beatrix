#include <beatrix/gui/MainComponent.h>
#include <beatrix/gui/TransportBar.h>
#include <beatrix/model/Project.h>
#include <beatrix/model/ProjectDocument.h>

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include <array>

#include "support/FakeTransport.h"

namespace
{
struct TempoFixture
{
    TempoFixture()
    {
        bar.setSize(beatrix::MainComponent::minimumWidth, beatrix::MainComponent::transportBarHeight);
    }

    template <typename T>
    T& child(const juce::String& id)
    {
        auto* component = dynamic_cast<T*>(bar.findChildWithID(id));
        REQUIRE(component != nullptr);
        return *component;
    }

    void click(const juce::String& id)
    {
        auto& button = child<juce::Button>(id);
        REQUIRE(button.onClick != nullptr);
        button.onClick();
    }

    void type(const juce::String& text)
    {
        child<juce::Label>("tempo").setText(text, juce::sendNotificationSync);
    }

    // The project, the label and the slider all show the same tempo.
    void checkTempo(double bpm)
    {
        INFO("expected tempo " << bpm);
        CHECK(document.project().tempo() == Catch::Approx(bpm));
        CHECK(child<juce::Label>("tempo").getText() == juce::String(bpm, 1));
        CHECK(child<juce::Slider>("tempoSlider").getValue() == Catch::Approx(bpm));
    }

    beatrix::ProjectDocument document; // default tempo 120 BPM
    beatrix::test::FakeTransport transport;
    beatrix::TransportBar bar{document, transport};
};
} // namespace

TEST_CASE("fine_buttons_change_tempo_by_a_tenth")
{
    TempoFixture fixture;
    fixture.checkTempo(120.0);

    fixture.click("tempoUpFine");
    fixture.checkTempo(120.1);

    fixture.click("tempoDownFine");
    fixture.click("tempoDownFine");
    fixture.checkTempo(119.9);
}

TEST_CASE("coarse_buttons_change_tempo_by_one")
{
    TempoFixture fixture;

    fixture.click("tempoUpCoarse");
    fixture.checkTempo(121.0);

    fixture.click("tempoDownCoarse");
    fixture.click("tempoDownCoarse");
    fixture.checkTempo(119.0);
}

TEST_CASE("slider_sets_tempo")
{
    TempoFixture fixture;
    auto& slider = fixture.child<juce::Slider>("tempoSlider");
    CHECK(slider.isHorizontal());
    CHECK(slider.getTextBoxPosition() == juce::Slider::NoTextBox); // the tempo field shows the value
    CHECK(slider.getMinimum() == Catch::Approx(40.0));
    CHECK(slider.getMaximum() == Catch::Approx(300.0));
    CHECK(slider.getInterval() == Catch::Approx(0.1));

    slider.setValue(133.72, juce::sendNotificationSync);

    fixture.checkTempo(133.7);
}

TEST_CASE("slider_follows_typed_tempo")
{
    TempoFixture fixture;

    fixture.type("174.5");

    fixture.checkTempo(174.5);
}

TEST_CASE("slider_follows_tempo_changes_from_outside")
{
    TempoFixture fixture;
    auto& slider = fixture.child<juce::Slider>("tempoSlider");

    fixture.document.modify([](beatrix::Project& project) { project.setTempo(90.0); });
    // Lets the bar's ~30 Hz timer fire without running the message loop. Gives up after a second.
    for (int attempt = 0; attempt < 100 && slider.getValue() > 90.0; ++attempt)
    {
        juce::Thread::sleep(10);
        juce::Timer::callPendingTimersSynchronously();
    }

    fixture.checkTempo(90.0);
}

TEST_CASE("tempo_clamps_at_limits")
{
    TempoFixture fixture;

    fixture.type("299.5");
    fixture.click("tempoUpCoarse");
    fixture.checkTempo(300.0);
    fixture.click("tempoUpFine");
    fixture.checkTempo(300.0);

    fixture.type("40.5");
    fixture.click("tempoDownCoarse");
    fixture.checkTempo(40.0);
    fixture.click("tempoDownFine");
    fixture.checkTempo(40.0);
}

TEST_CASE("tempo_controls_are_in_order_and_do_not_overlap_in_the_smallest_window")
{
    TempoFixture fixture;
    const std::array<juce::String, 7> ids{"tempoDownCoarse", "tempoDownFine", "tempo",      "tempoUpFine",
                                          "tempoUpCoarse",   "tempoSlider",   "masterMeter"};

    int previousRight = fixture.child<juce::Label>("stepCounter").getRight();
    for (const auto& id : ids)
    {
        INFO(id);
        const auto& component = fixture.child<juce::Component>(id);
        CHECK(component.isVisible());
        CHECK_FALSE(component.getBounds().isEmpty());
        CHECK(component.getX() >= previousRight);
        previousRight = component.getRight();
    }
}

TEST_CASE("tempo_buttons_show_arrows")
{
    TempoFixture fixture;

    CHECK(fixture.child<juce::TextButton>("tempoDownCoarse").getButtonText() == "<<");
    CHECK(fixture.child<juce::TextButton>("tempoDownFine").getButtonText() == "<");
    CHECK(fixture.child<juce::TextButton>("tempoUpFine").getButtonText() == ">");
    CHECK(fixture.child<juce::TextButton>("tempoUpCoarse").getButtonText() == ">>");
}
