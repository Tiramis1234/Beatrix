#include <beatrix/gui/MainComponent.h>
#include <beatrix/gui/WindowState.h>

#include <catch2/catch_test_macros.hpp>
#include <juce_data_structures/juce_data_structures.h>
#include <juce_gui_basics/juce_gui_basics.h>

#include <array>

namespace
{
constexpr int minimumWidth = beatrix::MainComponent::minimumWidth;
constexpr int minimumHeight = beatrix::MainComponent::minimumHeight;

// User settings in a file of their own, which is deleted when the test ends.
struct SettingsFile
{
    juce::TemporaryFile file{".settings"};
    juce::PropertiesFile settings{file.getFile(), juce::PropertiesFile::Options{}};
};

// A window that is never shown, at the size the app starts with.
class TestWindow final : public juce::DocumentWindow
{
public:
    TestWindow() : DocumentWindow("test", juce::Colours::black, allButtons)
    {
        setBounds(0, 0, minimumWidth, minimumHeight);
    }

    void closeButtonPressed() override
    {
    }
};

bool restore(juce::ResizableWindow& window, const juce::String& state)
{
    return beatrix::restoreWindowState(window, state, minimumWidth, minimumHeight);
}
} // namespace

TEST_CASE("window_state_round_trips")
{
    SettingsFile store;
    beatrix::saveWindowState(store.settings, "40 50 1300 800");

    // A new properties object reads the file, so the state has been written to disk.
    juce::PropertiesFile reopened(store.file.getFile(), juce::PropertiesFile::Options{});
    TestWindow restored;
    REQUIRE(restore(restored, beatrix::loadWindowState(reopened)));
    CHECK(restored.getBounds() == juce::Rectangle<int>(40, 50, 1300, 800));
}

TEST_CASE("saved_state_replaces_the_previous_one")
{
    SettingsFile store;
    beatrix::saveWindowState(store.settings, "10 10 1100 700");
    beatrix::saveWindowState(store.settings, "20 20 1200 750");

    CHECK(beatrix::loadWindowState(store.settings) == "20 20 1200 750");
}

TEST_CASE("missing_state_uses_default_size")
{
    SettingsFile store;
    TestWindow window;

    CHECK(beatrix::loadWindowState(store.settings).isEmpty());
    CHECK_FALSE(restore(window, beatrix::loadWindowState(store.settings)));
    CHECK(window.getWidth() == minimumWidth);
    CHECK(window.getHeight() == minimumHeight);
}

TEST_CASE("invalid_state_uses_default_size")
{
    const std::array<juce::String, 5> invalid{"garbage", "10 20 1100", "10 20 0 0", "10 20 -5 700", "fs 10 20"};
    for (const auto& state : invalid)
    {
        TestWindow window;
        INFO(state);
        CHECK_FALSE(restore(window, state));
        CHECK(window.getWidth() == minimumWidth);
        CHECK(window.getHeight() == minimumHeight);
    }
}

TEST_CASE("too_small_state_is_enlarged")
{
    TestWindow window;
    REQUIRE(restore(window, "10 10 300 200"));

    CHECK(window.getWidth() == minimumWidth);
    CHECK(window.getHeight() == minimumHeight);
}

TEST_CASE("only_the_small_side_of_a_state_is_enlarged")
{
    TestWindow narrow;
    REQUIRE(restore(narrow, "10 10 300 900"));
    CHECK(narrow.getWidth() == minimumWidth);
    CHECK(narrow.getHeight() == 900);

    TestWindow low;
    REQUIRE(restore(low, "10 10 1400 200"));
    CHECK(low.getWidth() == 1400);
    CHECK(low.getHeight() == minimumHeight);
}

TEST_CASE("state_at_exactly_the_minimum_is_kept")
{
    TestWindow window;
    window.setSize(1500, 900);

    REQUIRE(restore(window, "10 10 1024 640"));
    CHECK(window.getWidth() == minimumWidth);
    CHECK(window.getHeight() == minimumHeight);
}
