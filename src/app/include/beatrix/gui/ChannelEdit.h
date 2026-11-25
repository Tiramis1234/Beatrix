#pragma once

#include <beatrix/model/Channel.h>
#include <beatrix/model/Project.h>
#include <beatrix/model/ProjectDocument.h>

#include <functional>

namespace beatrix
{
// An editor keeps its channel index while channels are removed, so it may outlive its channel.

// The channel at the index, or null when the project has no such channel.
[[nodiscard]] const Channel* channelAt(const Project& project, int index);

// Changes the channel through the document; does nothing when the project has no such channel.
void modifyChannel(ProjectDocument& document, int index, const std::function<void(Channel&)>& change);
} // namespace beatrix
