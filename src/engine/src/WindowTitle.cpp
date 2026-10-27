#include <beatrix/engine/WindowTitle.h>
#include <beatrix/model/ProductInfo.h>

namespace beatrix
{
juce::String windowTitle()
{
    return productName() + " " + productVersion();
}
} // namespace beatrix
