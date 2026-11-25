#include <beatrix/gui/BeatrixLookAndFeel.h>
#include <beatrix/gui/ChannelEdit.h>
#include <beatrix/gui/EditorText.h>
#include <beatrix/gui/SynthEditor.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <iterator>
#include <memory>

namespace beatrix
{
namespace
{
constexpr int padding = 20;
constexpr int rowHeight = 40;
constexpr int gap = 12;
constexpr int waveformButtonWidth = 90;
constexpr int noteButtonWidth = 32;
constexpr int noteLabelWidth = 52;
constexpr int previewWidth = 92;
constexpr int plotHeight = 150;
constexpr int cardHeight = 96;
constexpr int plotPadding = 16;
constexpr int captionHeight = 12;
constexpr int lowestNote = 0;
constexpr int highestNote = 127;
constexpr float noteFontHeight = 14.0F;
constexpr float plotFontHeight = 10.0F;
constexpr float cornerSize = 6.0F;
constexpr float lineThickness = 2.0F;
constexpr float sustainShare = 0.3F;  // of the envelope drawing; the rest is split by the A, D and R times
constexpr float minimumShare = 0.04F; // so a zero-length segment still shows
constexpr float fillAlpha = 0.15F;
constexpr double timeMidPoint = 500.0;
constexpr double cutoffMidPoint = 1000.0;

const std::array<Waveform, 4> waveformOrder{Waveform::sine, Waveform::saw, Waveform::square, Waveform::triangle};
const std::array<const char*, 4> waveformNames{"Sine", "Saw", "Square", "Triangle"};
const juce::String waveformCaption{"WAVEFORM"};
const juce::String envelopeCaption{"AMP ENVELOPE"};

std::size_t indexOf(Waveform waveform)
{
    return static_cast<std::size_t>(waveform);
}

std::size_t indexOf(SynthEditor::Parameter parameter)
{
    return static_cast<std::size_t>(parameter);
}

// One period of the waveform at phase 0 to 1, between -1 and 1.
float shapeAt(Waveform waveform, float phase)
{
    switch (waveform)
    {
    case Waveform::sine:
        return std::sin(phase * juce::MathConstants<float>::twoPi);
    case Waveform::square:
        return phase < 0.5F ? 1.0F : -1.0F;
    case Waveform::triangle:
        return 1.0F - (4.0F * std::abs(phase - 0.5F));
    case Waveform::saw:
        break;
    }
    return (2.0F * phase) - 1.0F;
}

juce::String timeText(double milliseconds)
{
    return editorText::duration(static_cast<float>(milliseconds));
}

std::unique_ptr<ParameterCard> timeCard(const char* name, float maximumMs)
{
    auto card = std::make_unique<ParameterCard>(name, juce::Range<double>{0.0, maximumMs}, timeText, "0 ms",
                                                editorText::duration(maximumMs));
    card->slider().setSkewFactorFromMidPoint(timeMidPoint);
    return card;
}

// Draws the rounded panel behind a drawing and its caption.
void paintPanel(juce::Graphics& g, juce::Rectangle<int> area, const juce::String& caption)
{
    g.setColour(colours::graphite);
    g.fillRoundedRectangle(area.toFloat(), cornerSize);
    g.setColour(colours::line);
    g.drawRoundedRectangle(area.toFloat().reduced(0.5F), cornerSize, 1.0F);
    g.setColour(colours::muted);
    g.drawText(caption, area.reduced(gap, gap / 2).removeFromTop(captionHeight), juce::Justification::left, false);
}

// Where a drawing goes inside its panel, below the caption.
juce::Rectangle<float> plotIn(juce::Rectangle<int> area)
{
    return area.reduced(plotPadding).withTrimmedTop(plotPadding).toFloat();
}

template <typename Points>
juce::Path pathThrough(const Points& points)
{
    juce::Path path;
    path.startNewSubPath(points.front());
    std::for_each(std::next(points.begin()), points.end(), [&path](juce::Point<float> point) { path.lineTo(point); });
    return path;
}
} // namespace

SynthEditor::SynthEditor(ProjectDocument& document, int channelIndex, Transport& preview)
    : document_(document), channelIndex_(channelIndex), preview_(preview)
{
    for (const auto waveform : waveformOrder)
    {
        auto& button = waveforms_.at(indexOf(waveform));
        button = std::make_unique<juce::TextButton>(waveformNames.at(indexOf(waveform)));
        button->setColour(juce::TextButton::buttonOnColourId, colours::accent);
        button->onClick = [this, waveform]
        {
            SynthParams synth = shown_;
            synth.waveform = waveform;
            setSynth(synth);
        };
        addAndMakeVisible(*button);
    }

    noteDown_.onClick = [this]
    {
        SynthParams synth = shown_;
        synth.note = std::max(lowestNote, synth.note - 1);
        setSynth(synth);
    };
    noteUp_.onClick = [this]
    {
        SynthParams synth = shown_;
        synth.note = std::min(highestNote, synth.note + 1);
        setSynth(synth);
    };
    const juce::Font noteFont(juce::FontOptions(BeatrixLookAndFeel::monoFontName, noteFontHeight, juce::Font::plain));
    note_.setFont(noteFont);
    note_.setColour(juce::Label::textColourId, colours::cream);
    note_.setJustificationType(juce::Justification::centred);
    previewButton_.onClick = [this] { preview_.previewChannel(channelIndex_); };
    previewButton_.setColour(juce::TextButton::buttonColourId, colours::cream);
    previewButton_.setColour(juce::TextButton::textColourOffId, colours::graphite);

    cards_.at(indexOf(Parameter::attack)) = timeCard("Attack", 2000.0F);
    cards_.at(indexOf(Parameter::decay)) = timeCard("Decay", 5000.0F);
    cards_.at(indexOf(Parameter::sustain)) = std::make_unique<ParameterCard>(
        "Sustain", juce::Range<double>{0.0, 1.0},
        [](double value) { return editorText::percent(static_cast<float>(value)); }, "0 %", "100 %");
    cards_.at(indexOf(Parameter::release)) = timeCard("Release", 5000.0F);
    cards_.at(indexOf(Parameter::cutoff)) = std::make_unique<ParameterCard>(
        "Cutoff", juce::Range<double>{20.0, 20000.0},
        [](double value) { return editorText::frequency(static_cast<float>(value)); }, "20 Hz", "20 kHz");
    cards_.at(indexOf(Parameter::cutoff))->slider().setSkewFactorFromMidPoint(cutoffMidPoint);
    cards_.at(indexOf(Parameter::resonance)) = std::make_unique<ParameterCard>(
        "Resonance", juce::Range<double>{0.0, 1.0},
        [](double value) { return editorText::decimal(static_cast<float>(value)); }, "0", "1");
    cards_.at(indexOf(Parameter::gain)) = std::make_unique<ParameterCard>(
        "Gain", juce::Range<double>{minGainDb, maxGainDb}, [](double value)
        { return editorText::gain(static_cast<float>(value)); }, juce::String::fromUTF8("-\xe2\x88\x9e"), "+6 dB");

    const auto set = [this](Parameter parameter, float SynthParams::*field)
    {
        card(parameter).setChangeHandler(
            [this, field](double value)
            {
                SynthParams synth = shown_;
                synth.*field = static_cast<float>(value);
                setSynth(synth);
            });
    };
    set(Parameter::attack, &SynthParams::attackMs);
    set(Parameter::decay, &SynthParams::decayMs);
    set(Parameter::sustain, &SynthParams::sustain);
    set(Parameter::release, &SynthParams::releaseMs);
    set(Parameter::cutoff, &SynthParams::cutoffHz);
    set(Parameter::resonance, &SynthParams::resonance);
    set(Parameter::gain, &SynthParams::gainDb);

    for (auto* child : {static_cast<juce::Component*>(&noteDown_), static_cast<juce::Component*>(&noteUp_),
                        static_cast<juce::Component*>(&note_), static_cast<juce::Component*>(&previewButton_)})
    {
        addAndMakeVisible(child);
    }
    for (auto& parameterCard : cards_)
    {
        addAndMakeVisible(*parameterCard);
    }
    refresh(document_.project());
    document_.addListener(this);
}

SynthEditor::~SynthEditor()
{
    document_.removeListener(this);
}

juce::Button& SynthEditor::waveformButton(Waveform waveform)
{
    return *waveforms_.at(indexOf(waveform));
}

juce::Button& SynthEditor::noteDownButton()
{
    return noteDown_;
}

juce::Button& SynthEditor::noteUpButton()
{
    return noteUp_;
}

juce::Label& SynthEditor::noteLabel()
{
    return note_;
}

juce::Button& SynthEditor::previewButton()
{
    return previewButton_;
}

ParameterCard& SynthEditor::card(Parameter parameter)
{
    return *cards_.at(indexOf(parameter));
}

juce::Rectangle<int> SynthEditor::waveformArea() const
{
    return waveformArea_;
}

juce::Rectangle<int> SynthEditor::envelopeArea() const
{
    return envelopeArea_;
}

std::vector<juce::Point<float>> SynthEditor::waveformPoints(Waveform waveform, juce::Rectangle<float> area)
{
    constexpr int pointCount = drawnCycles * pointsPerCycle;
    std::vector<juce::Point<float>> points;
    points.reserve(static_cast<std::size_t>(pointCount) + 1);
    for (int point = 0; point <= pointCount; ++point)
    {
        // The last point ends the last period, at phase 1 instead of the next period's 0.
        const int inCycle = point % pointsPerCycle;
        const int phaseStep = (point == pointCount) ? pointsPerCycle : inCycle;
        const float phase = static_cast<float>(phaseStep) / static_cast<float>(pointsPerCycle);
        const float x = area.getX() + (area.getWidth() * static_cast<float>(point) / static_cast<float>(pointCount));
        const float y = area.getCentreY() - (shapeAt(waveform, phase) * area.getHeight() / 2.0F);
        points.emplace_back(x, y);
    }
    return points;
}

std::array<juce::Point<float>, 5> SynthEditor::envelopePoints(const SynthParams& synth, juce::Rectangle<float> area)
{
    const float total = std::max(1.0F, synth.attackMs + synth.decayMs + synth.releaseMs);
    const float timedShare = 1.0F - sustainShare;
    const auto widthOf = [&](float milliseconds)
    { return area.getWidth() * std::max(minimumShare, timedShare * milliseconds / total); };

    const float attackEnd = area.getX() + widthOf(synth.attackMs);
    const float decayEnd = attackEnd + widthOf(synth.decayMs);
    const float sustainEnd = std::min(area.getRight(), decayEnd + (area.getWidth() * sustainShare));
    const float sustainY = area.getBottom() - (synth.sustain * area.getHeight());
    return {area.getBottomLeft(),
            {attackEnd, area.getY()},
            {decayEnd, sustainY},
            {sustainEnd, sustainY},
            area.getBottomRight()};
}

void SynthEditor::paint(juce::Graphics& g)
{
    const juce::Font captionFont(
        juce::FontOptions(BeatrixLookAndFeel::monoFontName, plotFontHeight, juce::Font::plain));
    const juce::PathStrokeType stroke(lineThickness);
    g.setFont(captionFont);
    paintPanel(g, waveformArea_, waveformCaption);
    paintPanel(g, envelopeArea_, envelopeCaption);

    const auto wavePlot = plotIn(waveformArea_);
    const auto wavePoints = waveformPoints(shown_.waveform, wavePlot);
    const juce::Path wave = pathThrough(wavePoints);
    g.setColour(colours::line);
    g.drawHorizontalLine(juce::roundToInt(wavePlot.getCentreY()), wavePlot.getX(), wavePlot.getRight());
    g.setColour(colours::accent);
    g.strokePath(wave, stroke);

    const auto envelopePlot = plotIn(envelopeArea_);
    const auto corners = envelopePoints(shown_, envelopePlot);
    const juce::Path envelope = pathThrough(corners);
    g.setColour(colours::accent.withAlpha(fillAlpha));
    g.fillPath(envelope);
    g.setColour(colours::accent);
    g.strokePath(envelope, stroke);
}

void SynthEditor::resized()
{
    auto area = getLocalBounds().reduced(padding);
    auto top = area.removeFromTop(rowHeight);
    for (const auto waveform : waveformOrder)
    {
        waveforms_.at(indexOf(waveform))->setBounds(top.removeFromLeft(waveformButtonWidth));
    }
    previewButton_.setBounds(top.removeFromRight(previewWidth));
    top.removeFromRight(gap);
    noteUp_.setBounds(top.removeFromRight(noteButtonWidth));
    note_.setBounds(top.removeFromRight(noteLabelWidth));
    noteDown_.setBounds(top.removeFromRight(noteButtonWidth));

    area.removeFromTop(gap);
    auto plots = area.removeFromTop(plotHeight);
    waveformArea_ = plots.removeFromLeft((plots.getWidth() - gap) / 2);
    plots.removeFromLeft(gap);
    envelopeArea_ = plots;

    area.removeFromTop(gap);
    const auto layoutRow = [](juce::Rectangle<int> row, std::initializer_list<ParameterCard*> cards)
    {
        const int count = static_cast<int>(cards.size());
        const int width = (row.getWidth() - (gap * (count - 1))) / count;
        for (auto* rowCard : cards)
        {
            rowCard->setBounds(row.removeFromLeft(width));
            row.removeFromLeft(gap);
        }
    };
    layoutRow(area.removeFromTop(cardHeight), {&card(Parameter::attack), &card(Parameter::decay),
                                               &card(Parameter::sustain), &card(Parameter::release)});
    area.removeFromTop(gap);
    layoutRow(area.removeFromTop(cardHeight),
              {&card(Parameter::cutoff), &card(Parameter::resonance), &card(Parameter::gain)});
}

void SynthEditor::projectChanged(const Project& project)
{
    refresh(project);
}

void SynthEditor::refresh(const Project& project)
{
    const Channel* channel = channelAt(project, channelIndex_);
    if (channel == nullptr)
    {
        return;
    }

    shown_ = channel->synth();
    for (const auto waveform : waveformOrder)
    {
        waveforms_.at(indexOf(waveform))->setToggleState(waveform == shown_.waveform, juce::dontSendNotification);
    }
    const juce::String noteText = editorText::noteName(shown_.note);
    note_.setText(noteText, juce::dontSendNotification);
    card(Parameter::attack).setValue(shown_.attackMs);
    card(Parameter::decay).setValue(shown_.decayMs);
    card(Parameter::sustain).setValue(shown_.sustain);
    card(Parameter::release).setValue(shown_.releaseMs);
    card(Parameter::cutoff).setValue(shown_.cutoffHz);
    card(Parameter::resonance).setValue(shown_.resonance);
    card(Parameter::gain).setValue(shown_.gainDb);
    repaint();
}

void SynthEditor::setSynth(const SynthParams& synth)
{
    modifyChannel(document_, channelIndex_, [&synth](Channel& channel) { channel.setSynth(synth); });
}
} // namespace beatrix
