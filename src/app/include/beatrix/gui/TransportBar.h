#pragma once

#include <beatrix/gui/Transport.h>
#include <beatrix/model/ProjectDocument.h>

#include <juce_gui_basics/juce_gui_basics.h>

#include <functional>

namespace beatrix
{
class TransportBar final : public juce::Component, private juce::Timer
{
public:
    TransportBar(ProjectDocument& document, Transport& transport);

    void paint(juce::Graphics& g) override;
    void resized() override;

    // Called by the Audio settings button; the button does nothing without one.
    void setAudioSettingsHandler(std::function<void()> handler);

private:
    // A square button with a filled background (pink when toggled on) and an icon, as in the mockup.
    class IconButton final : public juce::Button
    {
    public:
        IconButton(const juce::String& name, juce::Path icon);

    private:
        void paintButton(juce::Graphics& g, bool highlighted, bool down) override;

        juce::Path icon_;
    };

    void timerCallback() override;
    void refresh();
    void nudgeTempo(double delta);
    void applyTypedTempo();

    ProjectDocument& document_;
    Transport& transport_;
    juce::Rectangle<int> counterPanel_; // rounded boxes behind the counter and the tempo, as in the mockup
    juce::Rectangle<int> tempoPanel_;
    IconButton stop_;
    IconButton play_;
    juce::Label stepCaption_;
    juce::Label stepCounter_;
    juce::TextButton tempoDown_{"-"};
    juce::Label tempo_;
    juce::Label bpmCaption_;
    juce::TextButton tempoUp_{"+"};
    juce::TextButton audioSettings_{"Audio settings"};
    std::function<void()> audioSettingsHandler_;

    JUCE_LEAK_DETECTOR(TransportBar)
};
} // namespace beatrix
