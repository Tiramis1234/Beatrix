#include <beatrix/model/ProductInfo.h>

namespace beatrix
{
juce::String productName()
{
    return "Beatrix";
}

juce::String productVersion()
{
    return BEATRIX_VERSION;
}
} // namespace beatrix
