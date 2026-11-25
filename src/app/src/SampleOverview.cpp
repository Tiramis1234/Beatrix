#include <beatrix/gui/BeatrixLookAndFeel.h>
#include <beatrix/gui/EditorText.h>
#include <beatrix/gui/SampleOverview.h>

#include <juce_audio_formats/juce_audio_formats.h>

#include <algorithm>
#include <cstddef>
#include <memory>
#include <utility>

namespace beatrix
{
namespace
{
constexpr int axisHeight = 20;
constexpr int padding = 12;
constexpr float barGap = 1.0F;
constexpr float axisFontHeight = 11.0F;
constexpr float cornerSize = 6.0F;
constexpr float millisecondsPerSecond = 1000.0F;

const juce::String noSampleText{"No sample loaded"};
const juce::String unreadableText{"Cannot read the file"};
const juce::String startText{"0 ms"};
} // namespace

SampleOverview::SampleOverview(StreamOpener opener) : open_(std::move(opener))
{
    clear(noSampleText);
}

void SampleOverview::setPath(const juce::String& path)
{
    if (path.isEmpty())
    {
        clear(noSampleText);
        return;
    }

    juce::AudioFormatManager formats;
    formats.registerBasicFormats();
    auto stream = open_(path);
    std::unique_ptr<juce::AudioFormatReader> reader;
    if (stream != nullptr)
    {
        reader.reset(formats.createReaderFor(std::move(stream)));
    }
    if (reader == nullptr || reader->lengthInSamples <= 0)
    {
        clear(unreadableText);
        return;
    }

    const auto length = static_cast<int>(reader->lengthInSamples);
    const auto channels = static_cast<int>(reader->numChannels);
    juce::AudioBuffer<float> audio(channels, length);
    reader->read(&audio, 0, length, 0, true, true);

    peaks_.assign(static_cast<std::size_t>(peakCount), 0.0F);
    for (int part = 0; part < peakCount; ++part)
    {
        // A file shorter than peakCount samples gives every part at least one sample.
        const int start = part * length / peakCount;
        const int end = std::max((part + 1) * length / peakCount, start + 1);
        float peak = 0.0F;
        for (int channel = 0; channel < channels; ++channel)
        {
            peak = std::max(peak, audio.getMagnitude(channel, start, end - start));
        }
        peaks_.at(static_cast<std::size_t>(part)) = peak;
    }
    lengthSeconds_ = static_cast<double>(length) / reader->sampleRate;
    info_ = editorText::sampleInfo(reader->sampleRate, channels, lengthSeconds_);
    repaint();
}

bool SampleOverview::hasSample() const
{
    return !peaks_.empty();
}

const juce::String& SampleOverview::info() const
{
    return info_;
}

const std::vector<float>& SampleOverview::peaks() const
{
    return peaks_;
}

double SampleOverview::lengthSeconds() const
{
    return lengthSeconds_;
}

void SampleOverview::paint(juce::Graphics& g)
{
    auto area = getLocalBounds();
    const auto axis = area.removeFromBottom(axisHeight);
    g.setColour(colours::graphite);
    g.fillRoundedRectangle(area.toFloat(), cornerSize);
    g.setColour(colours::line);
    g.drawRoundedRectangle(area.toFloat().reduced(0.5F), cornerSize, 1.0F);

    const juce::Font font(juce::FontOptions(BeatrixLookAndFeel::monoFontName, axisFontHeight, juce::Font::plain));
    g.setFont(font);
    g.setColour(colours::muted);
    if (!hasSample())
    {
        g.drawText(info_, area, juce::Justification::centred, false);
        return;
    }

    const juce::String endText = editorText::duration(static_cast<float>(lengthSeconds_) * millisecondsPerSecond);
    g.drawText(startText, axis, juce::Justification::centredLeft, false);
    g.drawText(endText, axis, juce::Justification::centredRight, false);

    const auto bars = area.reduced(padding).toFloat();
    const float barWidth = bars.getWidth() / static_cast<float>(peakCount);
    g.setColour(colours::accent);
    for (int part = 0; part < peakCount; ++part)
    {
        const float height = std::max(1.0F, peaks_.at(static_cast<std::size_t>(part)) * bars.getHeight());
        g.fillRect(bars.getX() + (static_cast<float>(part) * barWidth), bars.getCentreY() - (height / 2.0F),
                   std::max(1.0F, barWidth - barGap), height);
    }
}

void SampleOverview::clear(const juce::String& reason)
{
    info_ = reason;
    peaks_.clear();
    lengthSeconds_ = 0.0;
    repaint();
}
} // namespace beatrix
