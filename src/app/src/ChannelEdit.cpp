#include <beatrix/gui/ChannelEdit.h>

namespace beatrix
{
const Channel* channelAt(const Project& project, int index)
{
    if (index < 0 || index >= project.channelCount())
    {
        return nullptr;
    }
    return &project.channel(index);
}

void modifyChannel(ProjectDocument& document, int index, const std::function<void(Channel&)>& change)
{
    if (channelAt(document.project(), index) == nullptr)
    {
        return;
    }
    document.modify([index, &change](Project& project) { change(project.channel(index)); });
}
} // namespace beatrix
