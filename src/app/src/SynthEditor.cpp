#include <beatrix/gui/BeatrixLookAndFeel.h>
#include <beatrix/gui/EditorText.h>
#include <beatrix/gui/SynthEditor.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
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
constexpr int lowestNote = 0;
constexpr int highestNote = 127;
constexpr float plotFontHeight = 10.0F;
constexpr float cornerSize = 6.0F;
constexpr float lineThickness = 2.0F;
constexpr int cycles = 3; // periods of the waveform drawn
constexpr int pointsPerCycle = 64;
constexpr float sustainShare = 0.3F;  // of the envelope drawing; the rest is split by the A, D and R times
constexpr float minimumShare = 0.04F; // so a zero-length segment still shows
constexpr double timeMidPoint = 500.0;
constexpr double cutoffMidPoint = 1000.0;

const std::array<Waveform, 4> waveformOrder{Waveform::sine, Waveform::saw, Waveform::square, Waveform::triangle};
const std::array<const char*, 4> waveformNames{"Sine", "Saw", "Square", "Triangle"};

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
        return phase < 0.5F ? (4.0F * phase) - 1.0F : 3.0F - (4.0F * phase);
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
} // namespace

SynthEditor::SynthEditor(ProjectDocument& document, int channelIndex, Transport& preview)
    : document_(document), channelIndex_(channelIndex), preview_(preview)
{
    for (const auto waveform : waveformOrder)
    {
        auto& button = waveforms_.at(indexOf(waveform));
        button = std::make_unique<juce::TextButton>(waveformNames.at(indexOf(waveform)));
        button->setClickingTogglesState(false);
        button->setColour(juce::TextButton::buttonOnColourId, colours::accent);
        button->onClick = [this, waveform] { edit([waveform](SynthParams& synth) { synth.waveform = waveform; }); };
        addAndMakeVisible(*button);
    }

    noteDown_.onClick = [this] { edit([](SynthParams& synth) { synth.note = std::max(lowestNote, synth.note - 1); }); };
    noteUp_.onClick = [this] { edit([](SynthParams& synth) { synth.note = std::min(highestNote, synth.note + 1); }); };
    note_.setFont(juce::FontOptions(BeatrixLookAndFeel::monoFontName, 14.0F, juce::Font::plain));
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

    const auto set = [this](Parameter parameter, float SynthParams::* field)
    {
        card(parameter).onChange = [this, field](double value)
        { edit([field, value](SynthParams& synth) { synth.*field = static_cast<float>(value); }); };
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

void SynthEditor::paint(juce::Graphics& g)
{
    for (const auto area : {waveformArea_, envelopeArea_})
    {
        g.setColour(colours::graphite);
        g.fillRoundedRectangle(area.toFloat(), cornerSize);
        g.setColour(colours::line);
        g.drawRoundedRectangle(area.toFloat().reduced(0.5F), cornerSize, 1.0F);
    }
    g.setFont(juce::FontOptions(BeatrixLookAndFeel::monoFontName, plotFontHeight, juce::Font::plain));
    g.setColour(colours::muted);
    g.drawText("WAVEFORM", waveformArea_.reduced(gap, gap / 2).removeFromTop(gap), juce::Justification::left, false);
    g.drawText("AMP ENVELOPE", envelopeArea_.reduced(gap, gap / 2).removeFromTop(gap), juce::Justification::left,
               false);
    paintWaveform(g);
    paintEnvelope(g);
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
    if (channelIndex_ >= project.channelCount())
    {
        return;
    }

    shown_ = project.channel(channelIndex_).synth();
    for (const auto waveform : waveformOrder)
    {
        waveforms_.at(indexOf(waveform))->setToggleState(waveform == shown_.waveform, juce::dontSendNotification);
    }
    note_.setText(editorText::noteName(shown_.note), juce::dontSendNotification);
    card(Parameter::attack).setValue(shown_.attackMs);
    card(Parameter::decay).setValue(shown_.decayMs);
    card(Parameter::sustain).setValue(shown_.sustain);
    card(Parameter::release).setValue(shown_.releaseMs);
    card(Parameter::cutoff).setValue(shown_.cutoffHz);
    card(Parameter::resonance).setValue(shown_.resonance);
    card(Parameter::gain).setValue(shown_.gainDb);
    repaint();
}

void SynthEditor::edit(const std::function<void(SynthParams&)>& change)
{
    document_.modify(
        [this, &change](Project& project)
        {
            if (channelIndex_ < project.channelCount())
            {
                SynthParams synth = project.channel(channelIndex_).synth();
                change(synth);
                project.channel(channelIndex_).setSynth(synth);
            }
        });
}

void SynthEditor::paintWaveform(juce::Graphics& g) const
{
    const auto plot = waveformArea_.reduced(plotPadding).withTrimmedTop(plotPadding).toFloat();
    g.setColour(colours::line);
    g.drawHorizontalLine(juce::roundToInt(plot.getCentreY()), plot.getX(), plot.getRight());

    juce::Path path;
    const int points = cycles * pointsPerCycle;
    for (int point = 0; point <= points; ++point)
    {
        const float position = static_cast<float>(point) / static_cast<float>(pointsPerCycle);
        const float phase = point == points ? 1.0F : position - std::floor(position);
        const float x = plot.getX() + (plot.getWidth() * static_cast<float>(point) / static_cast<float>(points));
        const float y = plot.getCentreY() - (shapeAt(shown_.waveform, phase) * plot.getHeight() / 2.0F);
        if (point == 0)
        {
            path.startNewSubPath(x, y);
        }
        else
        {
            path.lineTo(x, y);
        }
    }
    g.setColour(colours::accent);
    g.strokePath(path, juce::PathStrokeType(lineThickness));
}

void SynthEditor::paintEnvelope(juce::Graphics& g) const
{
    const auto plot = envelopeArea_.reduced(plotPadding).withTrimmedTop(plotPadding).toFloat();
    const float total = std::max(1.0F, shown_.attackMs + shown_.decayMs + shown_.releaseMs);
    const float timed = 1.0F - sustainShare;
    const auto widthOf = [&](float milliseconds)
    { return plot.getWidth() * std::max(minimumShare, timed * milliseconds / total); };

    const float attackEnd = plot.getX() + widthOf(shown_.attackMs);
    const float decayEnd = attackEnd + widthOf(shown_.decayMs);
    const float sustainEnd = std::min(plot.getRight(), decayEnd + (plot.getWidth() * sustainShare));
    const float sustainY = plot.getBottom() - (shown_.sustain * plot.getHeight());

    juce::Path path;
    path.startNewSubPath(plot.getX(), plot.getBottom());
    path.lineTo(attackEnd, plot.getY());
    path.lineTo(decayEnd, sustainY);
    path.lineTo(sustainEnd, sustainY);
    path.lineTo(plot.getRight(), plot.getBottom());
    g.setColour(colours::accent.withAlpha(0.15F));
    g.fillPath(path);
    g.setColour(colours::accent);
    g.strokePath(path, juce::PathStrokeType(lineThickness));
}
} // namespace beatrix
