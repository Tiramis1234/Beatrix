#pragma once

#include <beatrix/gui/Transport.h>
#include <beatrix/model/Project.h>
#include <beatrix/model/ProjectDocument.h>

#include <juce_gui_basics/juce_gui_basics.h>

#include <array>
#include <memory>

namespace beatrix
{
// One non-modal InstrumentEditor window per channel (ADR-0037), titled with the channel name. Opening a channel again
// brings its window to the front; the close button only hides it. A window whose channel the project no longer has is
// destroyed. Message thread only; the document and the transport must outlive it.
class InstrumentEditorWindows final : private ProjectDocument::Listener
{
public:
    InstrumentEditorWindows(ProjectDocument& document, Transport& preview);
    ~InstrumentEditorWindows() override;

    InstrumentEditorWindows(const InstrumentEditorWindows&) = delete;
    InstrumentEditorWindows& operator=(const InstrumentEditorWindows&) = delete;
    InstrumentEditorWindows(InstrumentEditorWindows&&) = delete;
    InstrumentEditorWindows& operator=(InstrumentEditorWindows&&) = delete;

    // Shows the channel's editor window, creating it the first time. A channel the project does not have is ignored.
    void open(int channelIndex);
    // The channel's window, or nullptr when it was never opened or its channel is gone.
    [[nodiscard]] juce::DocumentWindow* window(int channelIndex) const;

private:
    void projectChanged(const Project& project) override;

    ProjectDocument& document_;
    Transport& preview_;
    std::array<std::unique_ptr<juce::DocumentWindow>, Project::maxChannels> windows_;

    JUCE_LEAK_DETECTOR(InstrumentEditorWindows)
};
} // namespace beatrix
