#include <catch2/catch_session.hpp>
#include <juce_events/juce_events.h>

// AudioHost posts to the JUCE message manager, so the real-time tests bring their own main that starts it.
int main(int argc, char* argv[])
{
    const juce::ScopedJuceInitialiser_GUI juce;
    return Catch::Session().run(argc, argv);
}
