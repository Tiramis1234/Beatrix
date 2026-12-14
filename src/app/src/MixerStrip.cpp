#include <beatrix/gui/BeatrixLookAndFeel.h>
#include <beatrix/gui/MixerStrip.h>
#include <beatrix/model/InstrumentParams.h>

namespace beatrix
{
namespace
{
constexpr float cornerSize = 6.0F;
constexpr int padding = 8;
constexpr int gap = 6;
constexpr int nameHeight = 24;
constexpr int panHeight = 20;
constexpr int buttonHeight = 24;
constexpr int buttonWidth = 28;
constexpr int valueBoxHeight = 22;
constexpr int meterWidth = 22;
constexpr float nameFontHeight = 13.0F;

juce::String decibelText(double decibels)
{
    if (decibels <= minGainDb)
    {
        return {juce::CharPointer_UTF8("-\xe2\x88\x9e dB")}; // minus infinity
    }
    return juce::String(decibels, 1) + " dB";
}
} // namespace

MixerStrip::MixerStrip(ProjectDocument& document, int channelIndex)
    : document_(document), channelIndex_(channelIndex),
      meter_(LevelMeter::Orientation::vertical, channelIndex == masterIndex ? colours::accent : colours::cream)
{
    name_.setComponentID("name");
    name_.setJustificationType(juce::Justification::centred);
    name_.setFont(juce::FontOptions(BeatrixLookAndFeel::uiFontName, nameFontHeight,
                                    isMaster() ? juce::Font::bold : juce::Font::plain));
    addAndMakeVisible(name_);

    pan_.setSliderStyle(juce::Slider::LinearHorizontal);
    pan_.setTextBoxStyle(juce::Slider::NoTextBox, true, 0, 0);
    pan_.setRange(-1.0, 1.0);
    pan_.setDoubleClickReturnValue(true, 0.0);
    pan_.onValueChange = [this]
    { edit([value = static_cast<float>(pan_.getValue())](MixerTrack& track) { track.pan = value; }); };
    addChildComponent(pan_);

    mute_.setClickingTogglesState(true);
    mute_.setColour(juce::TextButton::buttonOnColourId, colours::accent); // pink when on, as in the mockup
    mute_.onClick = [this] { edit([on = mute_.getToggleState()](MixerTrack& track) { track.mute = on; }); };
    addChildComponent(mute_);

    solo_.setClickingTogglesState(true);
    solo_.setColour(juce::TextButton::buttonOnColourId, colours::cream); // cream when on
    solo_.onClick = [this] { edit([on = solo_.getToggleState()](MixerTrack& track) { track.solo = on; }); };
    addChildComponent(solo_);

    meter_.setComponentID("meter");
    meter_.showClipIndicator(isMaster()); // only the master can clip: it has no limiter
    addAndMakeVisible(meter_);

    fader_.setSliderStyle(juce::Slider::LinearVertical);
    fader_.setTextBoxStyle(juce::Slider::TextBoxBelow, true, 80, valueBoxHeight);
    fader_.textFromValueFunction = decibelText; // before setRange, which fills the value box (#175)
    fader_.setRange(minGainDb, maxGainDb);
    fader_.setDoubleClickReturnValue(true, 0.0);
    fader_.onValueChange = [this]
    { edit([value = static_cast<float>(fader_.getValue())](MixerTrack& track) { track.volumeDb = value; }); };
    addAndMakeVisible(fader_);

    // The master has no pan, mute or solo (ADR-0021).
    pan_.setVisible(!isMaster());
    mute_.setVisible(!isMaster());
    solo_.setVisible(!isMaster());
}

juce::Slider& MixerStrip::volumeFader()
{
    return fader_;
}

juce::Slider& MixerStrip::panControl()
{
    return pan_;
}

juce::Button& MixerStrip::muteButton()
{
    return mute_;
}

juce::Button& MixerStrip::soloButton()
{
    return solo_;
}

LevelMeter& MixerStrip::levelMeter()
{
    return meter_;
}

void MixerStrip::refresh(const Project& project)
{
    name_.setText(isMaster() ? "Master" : project.channel(channelIndex_).name(), juce::dontSendNotification);

    const auto track = trackOf(project);
    fader_.setValue(track.volumeDb, juce::dontSendNotification);
    pan_.setValue(track.pan, juce::dontSendNotification);
    mute_.setToggleState(track.mute, juce::dontSendNotification);
    solo_.setToggleState(track.solo, juce::dontSendNotification);
}

void MixerStrip::paint(juce::Graphics& g)
{
    const auto bounds = getLocalBounds().toFloat();
    g.setColour(colours::panel);
    g.fillRoundedRectangle(bounds, cornerSize);
    g.setColour(colours::line);
    g.drawRoundedRectangle(bounds.reduced(0.5F), cornerSize, 1.0F);
}

void MixerStrip::resized()
{
    auto area = getLocalBounds().reduced(padding);
    name_.setBounds(area.removeFromTop(nameHeight));
    pan_.setBounds(area.removeFromTop(panHeight));
    area.removeFromTop(gap);

    auto buttons = area.removeFromTop(buttonHeight);
    const auto buttonsWidth = (buttonWidth * 2) + gap;
    buttons = buttons.withSizeKeepingCentre(buttonsWidth, buttonHeight);
    mute_.setBounds(buttons.removeFromLeft(buttonWidth));
    buttons.removeFromLeft(gap);
    solo_.setBounds(buttons);
    area.removeFromTop(gap);

    // The bars end where the fader's value box begins.
    auto meter = area.removeFromLeft(meterWidth);
    meter.removeFromBottom(valueBoxHeight);
    meter_.setBounds(meter);
    area.removeFromLeft(gap);
    fader_.setBounds(area);
}

bool MixerStrip::isMaster() const
{
    return channelIndex_ == masterIndex;
}

MixerTrack MixerStrip::trackOf(const Project& project) const
{
    return isMaster() ? project.master() : project.channel(channelIndex_).mixer();
}

void MixerStrip::edit(const std::function<void(MixerTrack&)>& change)
{
    document_.modify(
        [this, &change](Project& project)
        {
            auto track = trackOf(project);
            change(track);
            if (isMaster())
            {
                project.setMaster(track);
            }
            else
            {
                project.channel(channelIndex_).setMixer(track);
            }
        });
}
} // namespace beatrix
