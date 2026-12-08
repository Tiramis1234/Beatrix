#pragma once

#include <beatrix/gui/BeatrixLookAndFeel.h>
#include <beatrix/gui/LevelMeter.h>
#include <beatrix/gui/LevelMonitor.h>
#include <beatrix/gui/Transport.h>
#include <beatrix/model/ProjectDocument.h>

#include <juce_gui_basics/juce_gui_basics.h>

#include <functional>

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

    // Called by the Audio settings button; the button does nothing without one.
    void setAudioSettingsHandler(std::function<void()> handler);
    // Called by the Export WAV button; the button does nothing without one.
    void setExportHandler(std::function<void()> handler);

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
    void nudgeTempo(double delta);
    void applyTypedTempo();

    ProjectDocument& document_;
    Transport& transport_;
    juce::Rectangle<int> counterPanel_; // rounded boxes behind the counter and the tempo, as in the mockup
    juce::Rectangle<int> tempoPanel_;
    juce::Rectangle<int> logoSeparator_; // the line between "beatrix" and the file name; empty while it is hidden
    juce::ImageComponent logo_;
    juce::Label wordmark_;
    IconButton stop_;
    IconButton play_;
    juce::Label stepCaption_;
    juce::Label stepCounter_;
    juce::TextButton tempoDown_{"-"};
    juce::Label tempo_;
    juce::Label bpmCaption_;
    juce::TextButton tempoUp_{"+"};
    LevelMeter masterMeter_{LevelMeter::Orientation::horizontal, colours::accent};
    juce::Label masterCaption_;
    LevelMonitor* levelMonitor_ = nullptr;
    juce::TextButton audioSettings_{"Audio settings"};
    std::function<void()> audioSettingsHandler_;
    juce::TextButton exportWav_{"Export WAV"};
    std::function<void()> exportHandler_;
    juce::Label projectFileName_;

    JUCE_LEAK_DETECTOR(TransportBar)
};
} // namespace beatrix
