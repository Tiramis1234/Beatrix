#include <beatrix/engine/WindowTitle.h>
#include <beatrix/model/ProductInfo.h>

namespace beatrix
{
juce::String windowTitle()
{
    return productName() + " " + productVersion();
}

juce::String windowTitle(bool modified)
{
    return modified ? windowTitle() + " *" : windowTitle();
}
} // namespace beatrix
