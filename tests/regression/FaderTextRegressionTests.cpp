// #175: with a new project the fader value boxes showed a raw number such as 0.000000000 instead of decibels.

#include <beatrix/gui/MixerStrip.h>
#include <beatrix/gui/MixerView.h>
#include <beatrix/model/InstrumentParams.h>
#include <beatrix/model/ProjectDocument.h>

#include <catch2/catch_test_macros.hpp>

namespace
{
struct MixerFixture
{
    beatrix::ProjectDocument document;
    beatrix::MixerView view{document};

    beatrix::MixerStrip& master()
    {
        return view.strip(view.stripCount() - 1);
    }
};

// The text the slider's value box shows, as painted.
juce::String valueBoxText(juce::Slider& fader)
{
    juce::Label* valueBox = nullptr;
    for (auto* child : fader.getChildren())
    {
        if (auto* label = dynamic_cast<juce::Label*>(child); label != nullptr && valueBox == nullptr)
        {
            valueBox = label;
        }
    }
    REQUIRE(valueBox != nullptr);
    return valueBox->getText();
}

const juce::String minusInfinity{juce::CharPointer_UTF8("-\xe2\x88\x9e dB")};
} // namespace

TEST_CASE("master_fader_shows_db_text_on_start")
{
    MixerFixture fixture;

    CHECK(valueBoxText(fixture.master().volumeFader()) == "0.0 dB");
}

TEST_CASE("channel_fader_shows_db_text_on_start")
{
    MixerFixture fixture;

    for (int index = 0; index < fixture.view.stripCount() - 1; ++index)
    {
        CAPTURE(index);
        CHECK(valueBoxText(fixture.view.strip(index).volumeFader()) == "0.0 dB");
    }
}

TEST_CASE("minimum_shows_minus_infinity_text")
{
    MixerFixture fixture;
    auto& master = fixture.master().volumeFader();
    auto& channel = fixture.view.strip(0).volumeFader();

    master.setValue(beatrix::minGainDb, juce::sendNotificationSync); // dragged to the bottom
    channel.setValue(master.getMinimum(), juce::sendNotificationSync);

    CHECK(valueBoxText(master) == minusInfinity);
    CHECK(valueBoxText(channel) == minusInfinity);
}

TEST_CASE("minimum_from_the_project_shows_minus_infinity_text")
{
    beatrix::ProjectDocument document;
    document.modify(
        [](beatrix::Project& project)
        {
            auto master = project.master();
            master.volumeDb = beatrix::minGainDb;
            project.setMaster(master);
        });
    beatrix::MixerView view{document};

    CHECK(valueBoxText(view.strip(view.stripCount() - 1).volumeFader()) == minusInfinity);
}

TEST_CASE("maximum_shows_plus_six_db")
{
    MixerFixture fixture;
    auto& master = fixture.master().volumeFader();
    auto& channel = fixture.view.strip(0).volumeFader();

    master.setValue(beatrix::maxGainDb, juce::sendNotificationSync);
    channel.setValue(channel.getMaximum(), juce::sendNotificationSync);

    CHECK(valueBoxText(master) == "6.0 dB");
    CHECK(valueBoxText(channel) == "6.0 dB");
}
