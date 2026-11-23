#include <beatrix/gui/BeatrixLookAndFeel.h>
#include <beatrix/gui/SynthEditor.h>
#include <beatrix/gui/SynthShapes.h>
#include <beatrix/gui/ValueText.h>

#include <array>
#include <cmath>
#include <cstddef>
#include <initializer_list>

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
constexpr int viewInset = 12;
constexpr int letterHeight = 14;
constexpr float cornerSize = 6.0F;
constexpr float strokeWidth = 2.0F;
constexpr float fillAlpha = 0.15F;
constexpr float waveHeight = 0.8F; // of half the view, so the peaks stay off the edges
constexpr int cyclesShown = 4;
constexpr int pointsPerCycle = 64;
constexpr float smallFontHeight = 10.0F;
constexpr float noteFontHeight = 14.0F;
constexpr double attackMidpointMs = 250.0;
constexpr double decayMidpointMs = 500.0;
constexpr double minimumCutoffHz = 20.0;
constexpr double maximumCutoffHz = 20000.0;
constexpr double maximumAttackMs = 2000.0;
constexpr double maximumDecayMs = 5000.0;

constexpr std::array<const char*, 4> waveformNames{"Sine", "Saw", "Square", "Triangle"};

void setUpCaption(juce::Label& label, const juce::String& id, const juce::String& text,
                  juce::Justification justification = juce::Justification::centredLeft)
{
    label.setComponentID(id);
    label.setText(text, juce::dontSendNotification);
    label.setFont(juce::FontOptions(BeatrixLookAndFeel::monoFontName, smallFontHeight, juce::Font::plain));
    label.setColour(juce::Label::textColourId, colours::muted);
    label.setJustificationType(justification);
    label.setBorderSize({});
}

// The dark, outlined box both views draw in, with their caption in the top left corner. Returns the area left for
// the shape.
juce::Rectangle<float> paintViewBox(juce::Graphics& g, juce::Rectangle<float> bounds, const juce::String& caption)
{
    g.setColour(colours::graphite);
    g.fillRoundedRectangle(bounds, cornerSize);
    g.setColour(colours::line);
    g.drawRoundedRectangle(bounds.reduced(0.5F), cornerSize, 1.0F);

    auto area = bounds.reduced(viewInset);
    g.setColour(colours::muted);
    g.setFont(juce::FontOptions(BeatrixLookAndFeel::monoFontName, smallFontHeight, juce::Font::plain));
    g.drawText(caption, area.removeFromTop(captionHeight), juce::Justification::topLeft, false);
    return area;
}

void setUpTimeCard(ParameterCard& card, double maximum, double midpoint, float reset)
{
    auto& slider = card.slider();
    slider.setRange(0.0, maximum);
    slider.setSkewFactorFromMidPoint(midpoint);
    slider.setDoubleClickReturnValue(true, reset);
    slider.textFromValueFunction = durationText;
}
} // namespace

void SynthWaveformView::setWaveform(Waveform waveform)
{
    waveform_ = waveform;
    repaint();
}

void SynthWaveformView::paint(juce::Graphics& g)
{
    const auto name = juce::String(waveformNames.at(static_cast<std::size_t>(waveform_))).toUpperCase();
    const auto area =
        paintViewBox(g, getLocalBounds().toFloat(), juce::String(juce::CharPointer_UTF8("WAVEFORM \xc2\xb7 ")) + name);

    g.setColour(colours::line);
    g.drawHorizontalLine(juce::roundToInt(area.getCentreY()), area.getX(), area.getRight());

    juce::Path wave;
    const int points = cyclesShown * pointsPerCycle;
    for (int point = 0; point <= points; ++point)
    {
        const double cycles = static_cast<double>(point) / pointsPerCycle;
        // The last point closes the last cycle instead of starting a new one.
        const double phase = point == points ? 1.0 - 1e-9 : cycles - std::floor(cycles);
        const float x = area.getX() + (area.getWidth() * static_cast<float>(point) / static_cast<float>(points));
        const float y = area.getCentreY() - (waveformLevel(waveform_, phase) * area.getHeight() * waveHeight / 2.0F);
        if (point == 0)
        {
            wave.startNewSubPath(x, y);
        }
        else
        {
            wave.lineTo(x, y);
        }
    }
    g.setColour(colours::accent);
    g.strokePath(wave, juce::PathStrokeType(strokeWidth));
}

void EnvelopeView::setParams(const SynthParams& params)
{
    params_ = params;
    repaint();
}

void EnvelopeView::paint(juce::Graphics& g)
{
    auto area = paintViewBox(g, getLocalBounds().toFloat(), "AMP ENVELOPE");
    const auto letters = area.removeFromBottom(letterHeight);

    const auto corners = envelopePoints(params_);
    std::array<juce::Point<float>, corners.size()> mapped{};
    for (std::size_t index = 0; index < corners.size(); ++index)
    {
        const auto& corner = corners.at(index);
        mapped.at(index) = {area.getX() + (corner.x * area.getWidth()),
                            area.getBottom() - (corner.y * area.getHeight())};
    }

    juce::Path shape;
    shape.startNewSubPath(mapped.front());
    for (std::size_t index = 1; index < mapped.size(); ++index)
    {
        shape.lineTo(mapped.at(index));
    }
    auto filled = shape;
    filled.closeSubPath();
    g.setColour(colours::accent.withAlpha(fillAlpha));
    g.fillPath(filled);
    g.setColour(colours::accent);
    g.strokePath(shape, juce::PathStrokeType(strokeWidth));

    // A, D, S and R under the middle of their stage.
    g.setColour(colours::muted);
    g.setFont(juce::FontOptions(BeatrixLookAndFeel::monoFontName, smallFontHeight, juce::Font::plain));
    constexpr std::array<const char*, 4> stageNames{"A", "D", "S", "R"};
    for (std::size_t stage = 0; stage < stageNames.size(); ++stage)
    {
        const float middle = (mapped.at(stage).x + mapped.at(stage + 1).x) / 2.0F;
        g.drawText(stageNames.at(stage), letters.withX(middle - (letterHeight / 2.0F)).withWidth(letterHeight),
                   juce::Justification::centred, false);
    }
}

SynthEditor::SynthEditor(ProjectDocument& document, int channelIndex, Transport& preview)
    : document_(document), channelIndex_(channelIndex), preview_(preview), attack_("attack", "Attack", "0 ms", "2 s"),
      decay_("decay", "Decay", "0 ms", "5 s"), sustain_("sustain", "Sustain", "0 %", "100 %"),
      release_("release", "Release", "0 ms", "5 s"), cutoff_("cutoff", "Cutoff", "20 Hz", "20 kHz"),
      resonance_("resonance", "Resonance", "0", "1"),
      gain_("synthGain", "Gain", juce::CharPointer_UTF8("-\xe2\x88\x9e"), "+6 dB")
{
    setComponentID("synthEditor");
    const SynthParams defaults;

    for (std::size_t index = 0; index < waveforms_.size(); ++index)
    {
        auto& button = waveforms_.at(index);
        const juce::String name(waveformNames.at(index));
        button.setButtonText(name);
        button.setComponentID("waveform" + name);
        button.onClick = [this, index]
        { edit([index](SynthParams& params) { params.waveform = static_cast<Waveform>(index); }); };
        addAndMakeVisible(button);
    }

    setUpCaption(noteCaption_, "noteCaption", "Note", juce::Justification::centredRight);
    note_.setComponentID("note");
    note_.setFont(juce::FontOptions(BeatrixLookAndFeel::monoFontName, noteFontHeight, juce::Font::bold));
    note_.setColour(juce::Label::textColourId, colours::cream);
    note_.setJustificationType(juce::Justification::centred);
    noteDown_.setComponentID("noteDown");
    noteDown_.onClick = [this] { edit([](SynthParams& params) { --params.note; }); };
    noteUp_.setComponentID("noteUp");
    noteUp_.onClick = [this] { edit([](SynthParams& params) { ++params.note; }); };
    previewButton_.setComponentID("synthPreview");
    previewButton_.setColour(juce::TextButton::buttonColourId, colours::cream);
    previewButton_.setColour(juce::TextButton::textColourOffId, colours::graphite);
    previewButton_.onClick = [this] { preview_.previewChannel(channelIndex_); };

    waveformView_.setComponentID("waveformView");
    envelopeView_.setComponentID("envelopeView");
    setUpCaption(envelopeCaption_, "envelopeCaption", "ENVELOPE");
    setUpCaption(filterCaption_, "filterCaption", juce::CharPointer_UTF8("FILTER \xc2\xb7 OUTPUT"));

    setUpTimeCard(attack_, maximumAttackMs, attackMidpointMs, defaults.attackMs);
    attack_.onChange = [this](double value)
    { edit([value](SynthParams& params) { params.attackMs = static_cast<float>(value); }); };
    setUpTimeCard(decay_, maximumDecayMs, decayMidpointMs, defaults.decayMs);
    decay_.onChange = [this](double value)
    { edit([value](SynthParams& params) { params.decayMs = static_cast<float>(value); }); };
    setUpTimeCard(release_, maximumDecayMs, decayMidpointMs, defaults.releaseMs);
    release_.onChange = [this](double value)
    { edit([value](SynthParams& params) { params.releaseMs = static_cast<float>(value); }); };

    auto& sustain = sustain_.slider();
    sustain.setRange(0.0, 1.0);
    sustain.setDoubleClickReturnValue(true, defaults.sustain);
    sustain.textFromValueFunction = percentText;
    sustain_.onChange = [this](double value)
    { edit([value](SynthParams& params) { params.sustain = static_cast<float>(value); }); };

    auto& cutoff = cutoff_.slider();
    cutoff.setRange(minimumCutoffHz, maximumCutoffHz);
    // Logarithmic: the geometric middle of the range sits half way.
    cutoff.setSkewFactorFromMidPoint(std::sqrt(minimumCutoffHz * maximumCutoffHz));
    cutoff.setDoubleClickReturnValue(true, defaults.cutoffHz);
    cutoff.textFromValueFunction = frequencyText;
    cutoff_.onChange = [this](double value)
    { edit([value](SynthParams& params) { params.cutoffHz = static_cast<float>(value); }); };

    auto& resonance = resonance_.slider();
    resonance.setRange(0.0, 1.0);
    resonance.setDoubleClickReturnValue(true, defaults.resonance);
    resonance.textFromValueFunction = [](double value) { return juce::String(value, 2); };
    resonance_.onChange = [this](double value)
    { edit([value](SynthParams& params) { params.resonance = static_cast<float>(value); }); };

    auto& gain = gain_.slider();
    gain.setRange(minGainDb, maxGainDb);
    gain.setDoubleClickReturnValue(true, defaults.gainDb);
    gain.textFromValueFunction = decibelText;
    gain_.onChange = [this](double value)
    { edit([value](SynthParams& params) { params.gainDb = static_cast<float>(value); }); };

    for (auto* child : std::initializer_list<juce::Component*>{&noteCaption_, &noteDown_, &note_, &noteUp_,
                                                               &previewButton_, &waveformView_, &envelopeView_,
                                                               &envelopeCaption_, &filterCaption_, &attack_, &decay_,
                                                               &sustain_, &release_, &cutoff_, &resonance_, &gain_})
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
    note_.setText(noteName(params.note), juce::dontSendNotification);
    waveformView_.setWaveform(params.waveform);
    envelopeView_.setParams(params);
    attack_.setValue(params.attackMs);
    decay_.setValue(params.decayMs);
    sustain_.setValue(params.sustain);
    release_.setValue(params.releaseMs);
    cutoff_.setValue(params.cutoffHz);
    resonance_.setValue(params.resonance);
    gain_.setValue(params.gainDb);
}

void SynthEditor::edit(const std::function<void(SynthParams&)>& change)
{
    document_.modify(
        [this, &change](Project& project)
        {
            if (channelIndex_ >= project.channelCount())
            {
                return; // the channel is gone; its window is about to close
            }
            auto& channel = project.channel(channelIndex_);
            auto params = channel.synth();
            change(params);
            channel.setSynth(params);
        });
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

    // Two rows of cards with a caption each: four envelope cards, then three for the filter and the output.
    const auto layOutRow = [&area](juce::Label& caption, std::initializer_list<ParameterCard*> cards)
    {
        area.removeFromTop(sectionGap);
        caption.setBounds(area.removeFromTop(captionHeight));
        area.removeFromTop(captionGap);
        auto cardRow = area.removeFromTop(ParameterCard::preferredHeight);
        const auto count = static_cast<int>(cards.size());
        const int width = (cardRow.getWidth() - (gap * (count - 1))) / count;
        for (auto* card : cards)
        {
            card->setBounds(cardRow.removeFromLeft(width));
            cardRow.removeFromLeft(gap);
        }
    };
    layOutRow(envelopeCaption_, {&attack_, &decay_, &sustain_, &release_});
    layOutRow(filterCaption_, {&cutoff_, &resonance_, &gain_});
}
} // namespace beatrix
