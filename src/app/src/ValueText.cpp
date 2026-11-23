#include <beatrix/gui/ValueText.h>
#include <beatrix/model/InstrumentParams.h>

namespace beatrix
{
juce::String decibelText(double decibels)
{
    if (decibels <= minGainDb)
    {
        return {juce::CharPointer_UTF8("-\xe2\x88\x9e dB")}; // minus infinity
    }
    return juce::String(decibels, 1) + " dB";
}
} // namespace beatrix
