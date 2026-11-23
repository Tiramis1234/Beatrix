#include <beatrix/gui/BeatrixLookAndFeel.h>
#include <beatrix/gui/EditorStyle.h>
#include <beatrix/gui/SynthEditor.h>
#include <beatrix/gui/SynthShapes.h>
#include <beatrix/gui/ValueText.h>

#include <array>
#include <cstddef>
#include <functional>
#include <initializer_list>
#include <memory>
#include <utility>
#include <vector>

namespace beatrix
{
namespace
{
constexpr int padding = 20;
constexpr int gap = 20;
constexpr int smallGap = 4;
constexpr int rowHeight = 40;
constexpr int waveformButtonWidth = 96;
constexpr int previewWidth = 96;
constexpr int noteButtonWidth = 34;
constexpr int noteWidth = 56;
constexpr int noteCaptionWidth = 48;
constexpr int viewHeight = 160;
constexpr int captionHeight = 18;
constexpr int captionGap = 6;
constexpr int sectionGap = 14;
constexpr float viewInset = 12.0F;
constexpr float letterHeight = 14.0F;
constexpr float letterWidth = 14.0F;
constexpr float strokeWidth = 2.0F;
constexpr float fillAlpha = 0.15F;
constexpr std::size_t envelopeCards = 4; // the first row; cutoff, resonance and gain follow

constexpr std::array<const char*, 4> waveformNames{"Sine", "Saw", "Square", "Triangle"};
constexpr std::array<const char*, 4> stageLetters{"A", "D", "S", "R"};

const LabelStyle captionStyle{.typeface = BeatrixLookAndFeel::monoFontName,
                              .height = 10.0F,
                              .bold = false,
                              .colour = colours::muted,
                              .justification = juce::Justification::centredLeft};
const LabelStyle noteCaptionStyle{.typeface = BeatrixLookAndFeel::monoFontName,
                                  .height = 10.0F,
                                  .bold = false,
                                  .colour = colours::muted,
                                  .justification = juce::Justification::centredRight};
const LabelStyle stageStyle{.typeface = BeatrixLookAndFeel::monoFontName,
                            .height = 10.0F,
                            .bold = false,
                            .colour = colours::muted,
                            .justification = juce::Justification::centred};
const LabelStyle noteStyle{.typeface = BeatrixLookAndFeel::monoFontName,
                           .height = 14.0F,
                           .bold = true,
                           .colour = colours::cream,
                           .justification = juce::Justification::centred};

const juce::String noteText("Note");
const juce::String envelopeText("ENVELOPE");
const juce::String filterText(juce::CharPointer_UTF8("FILTER \xc2\xb7 OUTPUT"));
const juce::String amplitudeText("AMP ENVELOPE");

juce::String resonanceText(double value)
{
    return {value, 2};
}

// One slider card of the synth: its texts, its range with the value half way along the slider (the geometric middle
// makes the cutoff logarithmic, the arithmetic middle keeps a slider linear), and the parameter it edits. The
// double-click value is the SynthParams default.
struct CardSetup
{
    const char* id;
    const char* title;
    const char* minimum; // UTF-8
    const char* maximum;
    double low;
    double high;
    double middle;
    float SynthParams::* field;
    juce::String (*text)(double);
};

const std::array<CardSetup, 7> cardSetups{{
    {.id = "attack",
     .title = "Attack",
     .minimum = "0 ms",
     .maximum = "2 s",
     .low = 0.0,
     .high = 2000.0,
     .middle = 250.0,
     .field = &SynthParams::attackMs,
     .text = durationText},
    {.id = "decay",
     .title = "Decay",
     .minimum = "0 ms",
     .maximum = "5 s",
     .low = 0.0,
     .high = 5000.0,
     .middle = 500.0,
     .field = &SynthParams::decayMs,
     .text = durationText},
    {.id = "sustain",
     .title = "Sustain",
     .minimum = "0 %",
     .maximum = "100 %",
     .low = 0.0,
     .high = 1.0,
     .middle = 0.5,
     .field = &SynthParams::sustain,
     .text = percentText},
    {.id = "release",
     .title = "Release",
     .minimum = "0 ms",
     .maximum = "5 s",
     .low = 0.0,
     .high = 5000.0,
     .middle = 500.0,
     .field = &SynthParams::releaseMs,
     .text = durationText},
    {.id = "cutoff",
     .title = "Cutoff",
     .minimum = "20 Hz",
     .maximum = "20 kHz",
     .low = 20.0,
     .high = 20000.0,
     .middle = 632.455532,
     .field = &SynthParams::cutoffHz,
     .text = frequencyText},
    {.id = "resonance",
     .title = "Resonance",
     .minimum = "0",
     .maximum = "1",
     .low = 0.0,
     .high = 1.0,
     .middle = 0.5,
     .field = &SynthParams::resonance,
     .text = resonanceText},
    {.id = "synthGain",
     .title = "Gain",
     .minimum = "-\xe2\x88\x9e",
     .maximum = "+6 dB",
     .low = minGainDb,
     .high = maxGainDb,
     .middle = (minGainDb + maxGainDb) / 2.0,
     .field = &SynthParams::gainDb,
     .text = decibelText},
}};
} // namespace

// The write is a named function, not a temporary in the call, so mutation testing reports only the call (ADR-0037).
template <typename Change>
void SynthEditor::edit(const Change& change)
{
    const std::function<void(Project&)> write = [this, &change](Project& project)
    {
        if (channelIndex_ >= project.channelCount())
        {
            return; // the channel is gone; its window is about to close
        }
        auto& channel = project.channel(channelIndex_);
        auto params = channel.synth();
        change(params);
        channel.setSynth(params);
    };
    document_.modify(write);
}

SynthWaveformView::SynthWaveformView()
{
    setComponentIds({{&caption_, "waveformViewCaption"}});
    applyLabelStyle(caption_, captionStyle);
    addAndMakeVisible(caption_);
    setWaveform(waveform_);
}

void SynthWaveformView::setWaveform(Waveform waveform)
{
    waveform_ = waveform;
    const auto name = juce::String(waveformNames.at(static_cast<std::size_t>(waveform))).toUpperCase();
    const juce::String text = juce::String(juce::CharPointer_UTF8("WAVEFORM \xc2\xb7 ")) + name;
    caption_.setText(text, juce::dontSendNotification);
    repaint();
}

juce::Rectangle<float> SynthWaveformView::shapeArea() const
{
    return getLocalBounds().toFloat().reduced(viewInset).withTrimmedTop(captionHeight);
}

void SynthWaveformView::paint(juce::Graphics& g)
{
    paintPanel(g, getLocalBounds().toFloat(), colours::graphite);
    const auto area = shapeArea();
    g.setColour(colours::line);
    g.drawHorizontalLine(juce::roundToInt(area.getCentreY()), area.getX(), area.getRight());

    const auto wave = pathThrough(waveformPoints(waveform_, area));
    const juce::PathStrokeType stroke(strokeWidth);
    g.setColour(colours::accent);
    g.strokePath(wave, stroke);
}

void SynthWaveformView::resized()
{
    caption_.setBounds(getLocalBounds().reduced(juce::roundToInt(viewInset)).removeFromTop(captionHeight));
}

EnvelopeView::EnvelopeView()
{
    setComponentIds({{&caption_, "envelopeViewCaption"},
                     {&stageNames_.at(0), "stageAttack"},
                     {&stageNames_.at(1), "stageDecay"},
                     {&stageNames_.at(2), "stageSustain"},
                     {&stageNames_.at(3), "stageRelease"}});
    applyLabelStyle(caption_, captionStyle);
    caption_.setText(amplitudeText, juce::dontSendNotification);
    addAndMakeVisible(caption_);
    for (std::size_t stage = 0; stage < stageNames_.size(); ++stage)
    {
        auto& name = stageNames_.at(stage);
        applyLabelStyle(name, stageStyle);
        const juce::String letter(stageLetters.at(stage));
        name.setText(letter, juce::dontSendNotification);
        addAndMakeVisible(name);
    }
}

void EnvelopeView::setParams(const SynthParams& params)
{
    params_ = params;
    placeStageNames();
    repaint();
}

juce::Rectangle<float> EnvelopeView::shapeArea() const
{
    return getLocalBounds().toFloat().reduced(viewInset).withTrimmedTop(captionHeight).withTrimmedBottom(letterHeight);
}

void EnvelopeView::paint(juce::Graphics& g)
{
    paintPanel(g, getLocalBounds().toFloat(), colours::graphite);
    const auto area = shapeArea();
    std::vector<juce::Point<float>> corners;
    for (const auto& corner : envelopePoints(params_))
    {
        corners.push_back(mapToArea(corner, area));
    }

    // Filling closes the path from the end of the release back to the start.
    const auto shape = pathThrough(corners);
    g.setColour(colours::accent.withAlpha(fillAlpha));
    g.fillPath(shape);
    const juce::PathStrokeType stroke(strokeWidth);
    g.setColour(colours::accent);
    g.strokePath(shape, stroke);
}

void EnvelopeView::resized()
{
    caption_.setBounds(getLocalBounds().reduced(juce::roundToInt(viewInset)).removeFromTop(captionHeight));
    placeStageNames();
}

// Each name sits under the middle of its stage, just below the shape.
void EnvelopeView::placeStageNames()
{
    const auto area = shapeArea();
    const auto corners = envelopePoints(params_);
    for (std::size_t stage = 0; stage < stageNames_.size(); ++stage)
    {
        const float middle = (corners.at(stage).x + corners.at(stage + 1).x) / 2.0F;
        const float centre = area.getX() + (middle * area.getWidth());
        const juce::Rectangle<float> bounds(centre - (letterWidth / 2.0F), area.getBottom(), letterWidth, letterHeight);
        stageNames_.at(stage).setBounds(bounds.toNearestInt());
    }
}

SynthEditor::SynthEditor(ProjectDocument& document, int channelIndex, Transport& preview)
    : document_(document), channelIndex_(channelIndex), preview_(preview)
{
    setComponentIds({{this, "synthEditor"},
                     {&noteCaption_, "noteCaption"},
                     {&noteDown_, "noteDown"},
                     {&note_, "note"},
                     {&noteUp_, "noteUp"},
                     {&previewButton_, "synthPreview"},
                     {&waveformView_, "waveformView"},
                     {&envelopeView_, "envelopeView"},
                     {&envelopeCaption_, "envelopeCaption"},
                     {&filterCaption_, "filterCaption"}});

    for (std::size_t index = 0; index < waveforms_.size(); ++index)
    {
        auto& button = waveforms_.at(index);
        const juce::String name(waveformNames.at(index));
        const juce::String id = "waveform" + name;
        button.setButtonText(name);
        button.setComponentID(id);
        button.onClick = [this, index]
        { edit([index](SynthParams& params) { params.waveform = static_cast<Waveform>(index); }); };
        addAndMakeVisible(button);
    }

    applyLabelStyle(noteCaption_, noteCaptionStyle);
    applyLabelStyle(note_, noteStyle);
    applyLabelStyle(envelopeCaption_, captionStyle);
    applyLabelStyle(filterCaption_, captionStyle);
    noteCaption_.setText(noteText, juce::dontSendNotification);
    envelopeCaption_.setText(envelopeText, juce::dontSendNotification);
    filterCaption_.setText(filterText, juce::dontSendNotification);
    noteDown_.onClick = [this] { edit([](SynthParams& params) { --params.note; }); };
    noteUp_.onClick = [this] { edit([](SynthParams& params) { ++params.note; }); };
    previewButton_.setColour(juce::TextButton::buttonColourId, colours::cream);
    previewButton_.setColour(juce::TextButton::textColourOffId, colours::graphite);
    previewButton_.onClick = [this] { preview_.previewChannel(channelIndex_); };

    const SynthParams defaults;
    for (const auto& setup : cardSetups)
    {
        const juce::String minimum = juce::String::fromUTF8(setup.minimum);
        auto card = std::make_unique<ParameterCard>(setup.id, setup.title, minimum, setup.maximum);
        auto& slider = card->slider();
        slider.setRange(setup.low, setup.high);
        slider.setSkewFactorFromMidPoint(setup.middle);
        slider.setDoubleClickReturnValue(true, defaults.*setup.field);
        slider.textFromValueFunction = setup.text;
        const std::function<void(double)> onChange = [this, field = setup.field](double value)
        { edit([field, value](SynthParams& params) { params.*field = static_cast<float>(value); }); };
        card->setOnChange(onChange);
        addAndMakeVisible(*card);
        cards_.push_back(std::move(card));
    }

    for (auto* child :
         std::initializer_list<juce::Component*>{&noteCaption_, &noteDown_, &note_, &noteUp_, &previewButton_,
                                                 &waveformView_, &envelopeView_, &envelopeCaption_, &filterCaption_})
    {
        addAndMakeVisible(child);
    }
}

void SynthEditor::refresh(const Channel& channel)
{
    const auto& params = channel.synth();
    for (std::size_t index = 0; index < waveforms_.size(); ++index)
    {
        waveforms_.at(index).setToggleState(params.waveform == static_cast<Waveform>(index),
                                            juce::dontSendNotification);
    }
    const juce::String note = noteName(params.note);
    note_.setText(note, juce::dontSendNotification);
    waveformView_.setWaveform(params.waveform);
    envelopeView_.setParams(params);
    for (std::size_t index = 0; index < cards_.size(); ++index)
    {
        cards_.at(index)->setValue(params.*cardSetups.at(index).field);
    }
}

void SynthEditor::resized()
{
    auto area = getLocalBounds().reduced(padding);

    auto row = area.removeFromTop(rowHeight);
    for (auto& button : waveforms_)
    {
        button.setBounds(row.removeFromLeft(waveformButtonWidth));
        row.removeFromLeft(smallGap);
    }
    previewButton_.setBounds(row.removeFromRight(previewWidth));
    row.removeFromRight(gap);
    noteUp_.setBounds(row.removeFromRight(noteButtonWidth));
    note_.setBounds(row.removeFromRight(noteWidth));
    noteDown_.setBounds(row.removeFromRight(noteButtonWidth));
    row.removeFromRight(smallGap);
    noteCaption_.setBounds(row.removeFromRight(noteCaptionWidth));

    area.removeFromTop(gap);
    auto views = area.removeFromTop(viewHeight);
    waveformView_.setBounds(views.removeFromLeft((views.getWidth() - gap) / 2));
    views.removeFromLeft(gap);
    envelopeView_.setBounds(views);

    // Two rows of cards with a caption each: the envelope, then the filter and the output.
    const auto layOutRow = [this, &area](juce::Label& caption, std::size_t first, std::size_t last)
    {
        area.removeFromTop(sectionGap);
        caption.setBounds(area.removeFromTop(captionHeight));
        area.removeFromTop(captionGap);
        auto cardRow = area.removeFromTop(ParameterCard::preferredHeight);
        const auto count = static_cast<int>(last - first);
        const int width = (cardRow.getWidth() - (gap * (count - 1))) / count;
        for (std::size_t index = first; index < last; ++index)
        {
            cards_.at(index)->setBounds(cardRow.removeFromLeft(width));
            cardRow.removeFromLeft(gap);
        }
    };
    layOutRow(envelopeCaption_, 0, envelopeCards);
    layOutRow(filterCaption_, envelopeCards, cards_.size());
}
} // namespace beatrix
