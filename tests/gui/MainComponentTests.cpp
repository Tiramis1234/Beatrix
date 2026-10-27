#include <beatrix/gui/MainComponent.h>

#include <catch2/catch_test_macros.hpp>

#include <array>

namespace
{
std::array<juce::Component*, 3> childrenOf(beatrix::MainComponent& main)
{
    return {&main.transportBar(), &main.channelRack(), &main.mixerView()};
}
} // namespace

TEST_CASE("main_component_contains_transport_bar_channel_rack_and_mixer")
{
    beatrix::MainComponent main;

    for (auto* child : childrenOf(main))
    {
        CHECK(child->getParentComponent() == &main);
        CHECK(main.getIndexOfChildComponent(child) >= 0);
    }
}

TEST_CASE("main_component_children_are_visible")
{
    beatrix::MainComponent main;

    for (auto* child : childrenOf(main))
    {
        CHECK(child->isVisible());
    }
}

TEST_CASE("main_component_stacks_children_top_to_bottom")
{
    beatrix::MainComponent main;
    main.setSize(300, 600);

    CHECK(main.transportBar().getBounds() == juce::Rectangle<int>(0, 0, 300, 200));
    CHECK(main.channelRack().getBounds() == juce::Rectangle<int>(0, 200, 300, 200));
    CHECK(main.mixerView().getBounds() == juce::Rectangle<int>(0, 400, 300, 200));
}
