#include <catch2/catch_session.hpp>
#include <juce_gui_basics/juce_gui_basics.h>

// Components need the JUCE message manager and desktop, so the GUI tests bring their own main.
int main(int argc, char* argv[])
{
    const juce::ScopedJuceInitialiser_GUI juce;
    return Catch::Session().run(argc, argv);
}
