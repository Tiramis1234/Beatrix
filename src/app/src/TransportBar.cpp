#include <beatrix/gui/BeatrixLookAndFeel.h>
#include <beatrix/gui/Logo.h>
#include <beatrix/gui/TransportBar.h>
#include <beatrix/model/Pattern.h>
#include <beatrix/model/Project.h>

#include <functional>
#include <utility>

namespace beatrix
{
namespace
{
constexpr int buttonSize = 46;
constexpr float cornerSize = 6.0F;
constexpr int gap = 8;
constexpr int padding = 16;
constexpr int panelInset = 10;
constexpr int counterWidth = 112;
constexpr float captionHeight = 11.0F;
constexpr float counterHeight = 22.0F;
constexpr int fineTempoButtonWidth = 22;
constexpr int coarseTempoButtonWidth = 34; // narrower ones show "..." instead of the double arrow
constexpr int tempoWidth = 84;
constexpr int bpmCaptionWidth = 34;
constexpr int tempoSliderWidth = 88; // leaves the file name its full width in the smallest window
// Named, so that no call takes a temporary Mull cannot remove (see ExportWavPanel.cpp).
const juce::String tempoDownCoarseId{"tempoDownCoarse"};
const juce::String tempoDownFineId{"tempoDownFine"};
const juce::String tempoUpFineId{"tempoUpFine"};
const juce::String tempoUpCoarseId{"tempoUpCoarse"};
const juce::String tempoSliderId{"tempoSlider"};
const juce::String projectFileNameId{"projectFileName"};
const juce::String untitledFileName{"untitled.btx"};
constexpr int projectFileNameWidth = 160;
const juce::String logoId{"logo"};
constexpr int logoSize = 30; // the mark's size in the mockup
constexpr float projectFileNameFontHeight = 12.0F;
constexpr int masterMeterWidth = 116;
constexpr int masterMeterHeight = 24;
constexpr int masterCaptionWidth = 60;
constexpr double fineTempoStep = 0.1; // BPM
constexpr double coarseTempoStep = 1.0;
constexpr int refreshRateHz = 30;

juce::Path stopIcon()
{
    juce::Path path;
    path.addRectangle(0.0F, 0.0F, 1.0F, 1.0F);
    return path;
}

juce::Path playIcon()
{
    juce::Path path;
    path.addTriangle(0.0F, 0.0F, 0.0F, 1.0F, 0.87F, 0.5F);
    return path;
}
} // namespace

TransportBar::IconButton::IconButton(const juce::String& name, juce::Path icon)
    : juce::Button(name), icon_(std::move(icon))
{
}

void TransportBar::IconButton::paintButton(juce::Graphics& g, bool highlighted, bool down)
{
    const auto bounds = getLocalBounds().toFloat();
    auto background = getToggleState() ? colours::accent : colours::panel;
    if (highlighted || down)
    {
        background = background.brighter(0.1F);
    }
    g.setColour(background);
    g.fillRoundedRectangle(bounds, cornerSize);

    const auto iconArea = bounds.withSizeKeepingCentre(bounds.getWidth() * 0.32F, bounds.getHeight() * 0.32F);
    g.setColour(colours::cream);
    g.fillPath(icon_, icon_.getTransformToScaleToFit(iconArea, true));
}

TransportBar::TransportBar(ProjectDocument& document, Transport& transport)
    : document_(document), transport_(transport), stop_("Stop", stopIcon()), play_("Play", playIcon())
{
    stop_.setComponentID("stop");
    stop_.onClick = [this]
    {
        transport_.stop();
        refresh();
    };
    addAndMakeVisible(stop_);

    play_.setComponentID("play");
    play_.onClick = [this]
    {
        transport_.play();
        refresh();
    };
    addAndMakeVisible(play_);

    stepCaption_.setText("STEP", juce::dontSendNotification);
    stepCaption_.setFont(juce::FontOptions(BeatrixLookAndFeel::monoFontName, captionHeight, juce::Font::plain));
    stepCaption_.setColour(juce::Label::textColourId, colours::muted);
    addAndMakeVisible(stepCaption_);

    stepCounter_.setComponentID("stepCounter");
    stepCounter_.setFont(juce::FontOptions(BeatrixLookAndFeel::monoFontName, counterHeight, juce::Font::bold));
    addAndMakeVisible(stepCounter_);

    addTempoButton(tempoDownCoarse_, tempoDownCoarseId, -coarseTempoStep);
    addTempoButton(tempoDownFine_, tempoDownFineId, -fineTempoStep);

    tempo_.setComponentID("tempo");
    tempo_.setFont(juce::FontOptions(BeatrixLookAndFeel::monoFontName, counterHeight, juce::Font::bold));
    tempo_.setJustificationType(juce::Justification::centredRight);
    tempo_.setEditable(false, true, false); // double-click to type a tempo
    tempo_.onTextChange = [this] { applyTypedTempo(); };
    addAndMakeVisible(tempo_);

    bpmCaption_.setText("BPM", juce::dontSendNotification);
    bpmCaption_.setFont(juce::FontOptions(BeatrixLookAndFeel::monoFontName, captionHeight, juce::Font::plain));
    bpmCaption_.setColour(juce::Label::textColourId, colours::muted);
    addAndMakeVisible(bpmCaption_);

    addTempoButton(tempoUpFine_, tempoUpFineId, fineTempoStep);
    addTempoButton(tempoUpCoarse_, tempoUpCoarseId, coarseTempoStep);
    // Adjoining buttons join up, which also leaves more room for the arrows.
    tempoDownCoarse_.setConnectedEdges(juce::Button::ConnectedOnRight);
    tempoDownFine_.setConnectedEdges(juce::Button::ConnectedOnLeft);
    tempoUpFine_.setConnectedEdges(juce::Button::ConnectedOnRight);
    tempoUpCoarse_.setConnectedEdges(juce::Button::ConnectedOnLeft);

    tempoSlider_.setComponentID(tempoSliderId);
    tempoSlider_.setRange(Project::minTempo, Project::maxTempo, fineTempoStep);
    tempoSlider_.onValueChange = [this] { setTempo(tempoSlider_.getValue()); };
    addAndMakeVisible(tempoSlider_);

    masterMeter_.setComponentID("masterMeter");
    masterMeter_.showClipIndicator(true);
    masterMeter_.setClipResetHandler(
        [this]
        {
            if (levelMonitor_ != nullptr)
            {
                levelMonitor_->resetMasterClip();
            }
        });
    addAndMakeVisible(masterMeter_);

    masterCaption_.setComponentID("masterCaption");
    masterCaption_.setText("MASTER", juce::dontSendNotification);
    masterCaption_.setFont(juce::FontOptions(BeatrixLookAndFeel::monoFontName, captionHeight, juce::Font::plain));
    masterCaption_.setColour(juce::Label::textColourId, colours::muted);
    addAndMakeVisible(masterCaption_);

    // The logo mark at the left edge, as in the mockup; the image is scaled down to fit and keeps its proportions.
    logo_.setComponentID(logoId);
    // Named, not a temporary, so Mull removes the call rather than the image's destructor.
    const juce::Image logo = logoImage();
    logo_.setImage(logo, juce::RectanglePlacement::centred);
    addAndMakeVisible(logo_);

    // Grey monospace right of the logo, as in the mockup.
    projectFileName_.setComponentID(projectFileNameId);
    projectFileName_.setColour(juce::Label::textColourId, colours::muted);
    // Named, like the texts below, so that no call takes a temporary Mull cannot remove (see ExportWavPanel.cpp).
    const juce::Font fileNameFont(
        juce::FontOptions(BeatrixLookAndFeel::monoFontName, projectFileNameFontHeight, juce::Font::plain));
    projectFileName_.setFont(fileNameFont);
    setProjectFileName(juce::File());
    addAndMakeVisible(projectFileName_);

    refresh();
    // The playhead moves on the audio thread; polling at about 30 Hz keeps the counter in step (architecture.md).
    startTimerHz(refreshRateHz);
}

TransportBar::~TransportBar()
{
    if (levelMonitor_ != nullptr)
    {
        levelMonitor_->removeListener(this);
    }
}

void TransportBar::setLevelMonitor(LevelMonitor& monitor)
{
    levelMonitor_ = &monitor;
    monitor.addListener(this);
}

LevelMeter& TransportBar::masterMeter()
{
    return masterMeter_;
}

void TransportBar::setProjectFileName(const juce::File& file)
{
    const bool untitled = file == juce::File();
    const juce::String name = untitled ? untitledFileName : file.getFileName();
    const juce::String fullPath = untitled ? juce::String() : file.getFullPathName();
    projectFileName_.setText(name, juce::dontSendNotification);
    projectFileName_.setTooltip(fullPath);
}

juce::String TransportBar::projectFileName() const
{
    return projectFileName_.getText();
}

void TransportBar::paint(juce::Graphics& g)
{
    for (const auto& panel : {counterPanel_, tempoPanel_})
    {
        g.setColour(colours::panel);
        g.fillRoundedRectangle(panel.toFloat(), cornerSize);
        g.setColour(colours::line);
        g.drawRoundedRectangle(panel.toFloat().reduced(0.5F), cornerSize, 1.0F);
    }
}

void TransportBar::resized()
{
    auto area = getLocalBounds().reduced(padding, (getHeight() - buttonSize) / 2);
    masterCaption_.setBounds(area.removeFromRight(masterCaptionWidth));
    masterMeter_.setBounds(
        area.removeFromRight(masterMeterWidth).withSizeKeepingCentre(masterMeterWidth, masterMeterHeight));
    // The file name takes what the controls leave, up to its full width, so it never pushes the tempo under the
    // master meter in a narrow window.
    const int tempoPanelWidth = ((fineTempoButtonWidth + coarseTempoButtonWidth) * 2) + tempoWidth + bpmCaptionWidth;
    // Stop, Play, the counter, the tempo and its slider with their gaps, the gap before the file name and the one after
    // the slider.
    const int controlsWidth = (buttonSize * 2) + gap + (gap * 2) + counterWidth + (gap * 2) + tempoPanelWidth +
                              (gap * 2) + tempoSliderWidth + (gap * 2 * 2);
    logo_.setBounds(area.removeFromLeft(logoSize).withSizeKeepingCentre(logoSize, logoSize));
    area.removeFromLeft(gap * 2);
    const int fileNameWidth = juce::jlimit(0, projectFileNameWidth, area.getWidth() - controlsWidth);
    projectFileName_.setBounds(area.removeFromLeft(fileNameWidth));
    area.removeFromLeft(gap * 2);
    stop_.setBounds(area.removeFromLeft(buttonSize));
    area.removeFromLeft(gap);
    play_.setBounds(area.removeFromLeft(buttonSize));
    area.removeFromLeft(gap * 2);

    counterPanel_ = area.removeFromLeft(counterWidth);
    auto counter = counterPanel_.reduced(panelInset, 0);
    stepCaption_.setBounds(counter.removeFromTop(counter.getHeight() / 3));
    stepCounter_.setBounds(counter);
    area.removeFromLeft(gap * 2);

    tempoPanel_ = area.removeFromLeft(tempoPanelWidth);
    auto tempo = tempoPanel_;
    tempoDownCoarse_.setBounds(tempo.removeFromLeft(coarseTempoButtonWidth));
    tempoDownFine_.setBounds(tempo.removeFromLeft(fineTempoButtonWidth));
    tempoUpCoarse_.setBounds(tempo.removeFromRight(coarseTempoButtonWidth));
    tempoUpFine_.setBounds(tempo.removeFromRight(fineTempoButtonWidth));
    bpmCaption_.setBounds(tempo.removeFromRight(bpmCaptionWidth));
    tempo_.setBounds(tempo);
    area.removeFromLeft(gap * 2);
    tempoSlider_.setBounds(area.removeFromLeft(tempoSliderWidth));
}

void TransportBar::timerCallback()
{
    refresh();
}

void TransportBar::levelsChanged(const Levels& levels)
{
    masterMeter_.setPeak(levels.master);
    masterMeter_.setClipped(levels.masterClipped);
}

void TransportBar::refresh()
{
    play_.setToggleState(transport_.isPlaying(), juce::dontSendNotification);

    // Stopped (−1) shows step 1, where playback starts.
    const int step = juce::jmax(transport_.playheadStep(), 0) + 1;
    stepCounter_.setText(juce::String(step).paddedLeft('0', 2) + " / " + juce::String(document_.project().stepCount()),
                         juce::dontSendNotification);

    tempoSlider_.setValue(document_.project().tempo(), juce::dontSendNotification);

    // setText closes an open editor and discards what the user typed.
    if (!tempo_.isBeingEdited())
    {
        tempo_.setText(juce::String(document_.project().tempo(), 1), juce::dontSendNotification);
    }
}

void TransportBar::addTempoButton(juce::TextButton& button, const juce::String& id, double delta)
{
    button.setComponentID(id);
    button.onClick = [this, delta] { setTempo(document_.project().tempo() + delta); };
    addAndMakeVisible(button);
}

void TransportBar::setTempo(double bpm)
{
    // Project::setTempo clamps to 40-300 BPM and rounds to 0.1 BPM.
    // Named, not a temporary, so Mull removes the call rather than the function's destructor.
    const std::function<void(Project&)> edit = [bpm](Project& project) { project.setTempo(bpm); };
    document_.modify(edit);
    refresh();
}

void TransportBar::applyTypedTempo()
{
    const auto text = tempo_.getText().trim();
    // getDoubleValue() reads anything that is not a number as 0, which would clamp to 40 BPM.
    if (text.containsOnly("0123456789.") && text.containsAnyOf("0123456789"))
    {
        setTempo(text.getDoubleValue());
    }
    refresh(); // shows the old tempo again for text that is not a number
}
} // namespace beatrix
