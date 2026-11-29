#pragma once

#include <beatrix/engine/PeakMeter.h>

#include <juce_gui_basics/juce_gui_basics.h>

#include <array>
#include <cstdint>
#include <functional>

namespace beatrix
{
// A stereo level meter: two bars that rise with the peaks it is given and fall between them, on a decibel scale from
// -60 dBFS to 0 dBFS. Vertical bars (left, right) sit in a mixer strip; horizontal ones (left above right) in the
// transport bar. A master meter also shows a clip lamp, which stays lit until it is clicked.
class LevelMeter final : public juce::Component
{
public:
    enum class Orientation : std::uint8_t
    {
        vertical,
        horizontal
    };

    static constexpr float floorDb = -60.0F;               // the bottom of the scale
    static constexpr float decayPerPoll = 1.0F / -floorDb; // the bars fall 1 dB per poll, about 30 dB/s at 30 Hz

    LevelMeter(Orientation orientation, juce::Colour barColour);

    // Raises each bar to the peak if that is higher than the bar; otherwise the bar falls by one decay step. The
    // caller polls at a steady rate, so the fall takes the same time at any level.
    void setPeak(const StereoPeak& peak);
    [[nodiscard]] float level(int channel) const; // 0 (-60 dBFS or less) to 1 (0 dBFS or more); 0 left, 1 right
    [[nodiscard]] juce::Rectangle<int> barBounds(int channel) const;

    void showClipIndicator(bool show); // off by default
    void setClipped(bool clipped);
    [[nodiscard]] bool clipped() const;
    // Called after a click on the lit lamp has cleared it; the owner clears the clip in the engine.
    void setClipResetHandler(std::function<void()> handler);

    void paint(juce::Graphics& g) override;
    void resized() override;

private:
    // A round lamp: pink while the master has clipped, dark otherwise.
    class ClipLamp final : public juce::Button
    {
    public:
        ClipLamp();

    private:
        void paintButton(juce::Graphics& g, bool highlighted, bool down) override;
    };

    [[nodiscard]] bool isVertical() const;

    Orientation orientation_;
    juce::Colour barColour_;
    std::array<float, 2> levels_{};
    std::array<juce::Rectangle<int>, 2> bars_;
    ClipLamp lamp_;
    std::function<void()> clipResetHandler_;

    JUCE_LEAK_DETECTOR(LevelMeter)
};
} // namespace beatrix
