#pragma once

#include <beatrix/gui/BeatrixLookAndFeel.h>
#include <beatrix/gui/LevelMeter.h>
#include <beatrix/gui/LevelMonitor.h>
#include <beatrix/gui/Transport.h>
#include <beatrix/model/ProjectDocument.h>

#include <juce_gui_basics/juce_gui_basics.h>

namespace beatrix
{
class TransportBar final : public juce::Component, private juce::Timer, private LevelMonitor::Listener
{
public:
    TransportBar(ProjectDocument& document, Transport& transport);
    ~TransportBar() override;

    TransportBar(const TransportBar&) = delete;
    TransportBar& operator=(const TransportBar&) = delete;
    TransportBar(TransportBar&&) = delete;
    TransportBar& operator=(TransportBar&&) = delete;

    // Shows the master peak in the master meter, and a click on its clip lamp resets the clip there. The monitor must
    // outlive the bar. Without one the meter stays empty.
    void setLevelMonitor(LevelMonitor& monitor);
    LevelMeter& masterMeter();

    void paint(juce::Graphics& g) override;
    void resized() override;

    // Shows the project's file name with its extension and its full path as the tooltip; an empty File shows
    // "untitled.btx" without a tooltip.
    void setProjectFileName(const juce::File& file);
    [[nodiscard]] juce::String projectFileName() const; // component ID "projectFileName"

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
    void levelsChanged(const Levels& levels) override;
    void refresh();
    void addTempoButton(juce::TextButton& button, const juce::String& id, double delta);
    void setTempo(double bpm);
    void applyTypedTempo();

    ProjectDocument& document_;
    Transport& transport_;
    juce::Rectangle<int> counterPanel_; // rounded boxes behind the counter and the tempo, as in the mockup
    juce::Rectangle<int> tempoPanel_;
    juce::ImageComponent logo_;
    IconButton stop_;
    IconButton play_;
    juce::Label stepCaption_;
    juce::Label stepCounter_;
    juce::TextButton tempoDownCoarse_{"<<"};
    juce::TextButton tempoDownFine_{"<"};
    juce::Label tempo_;
    juce::Label bpmCaption_;
    juce::TextButton tempoUpFine_{">"};
    juce::TextButton tempoUpCoarse_{">>"};
    juce::Slider tempoSlider_{juce::Slider::LinearHorizontal, juce::Slider::NoTextBox};
    LevelMeter masterMeter_{LevelMeter::Orientation::horizontal, colours::accent};
    juce::Label masterCaption_;
    LevelMonitor* levelMonitor_ = nullptr;
    juce::Label projectFileName_;

    JUCE_LEAK_DETECTOR(TransportBar)
};
} // namespace beatrix
