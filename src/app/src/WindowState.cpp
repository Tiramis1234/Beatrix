#include <beatrix/gui/WindowState.h>

#include <algorithm>

namespace beatrix
{
namespace
{
constexpr auto stateKey = "windowState";
} // namespace

juce::String loadWindowState(juce::PropertiesFile& settings)
{
    return settings.getValue(stateKey);
}

void saveWindowState(juce::PropertiesFile& settings, const juce::String& state)
{
    settings.setValue(stateKey, state);
    settings.saveIfNeeded();
}

bool restoreWindowState(juce::ResizableWindow& window, const juce::String& state, int minWidth, int minHeight)
{
    if (!window.restoreWindowStateFromString(state))
    {
        return false;
    }
    // A state saved by an older version or edited by hand may be smaller than the layout allows.
    window.setSize(std::max(window.getWidth(), minWidth), std::max(window.getHeight(), minHeight));
    return true;
}
} // namespace beatrix
