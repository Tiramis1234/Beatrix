#pragma once

#include <beatrix/engine/Engine.h>
#include <beatrix/model/Project.h>
#include <beatrix/model/ProjectDocument.h>

namespace beatrix
{
// Keeps the engine on the document's project: hands it every change as a new snapshot. Message thread only; the
// document and the engine must outlive the bridge.
class EngineBridge final : public ProjectDocument::Listener
{
public:
    EngineBridge(ProjectDocument& document, Engine& engine); // publishes the current project immediately
    EngineBridge(const EngineBridge&) = delete;
    EngineBridge(EngineBridge&&) = delete;
    EngineBridge& operator=(const EngineBridge&) = delete;
    EngineBridge& operator=(EngineBridge&&) = delete;
    ~EngineBridge() override;
    void projectChanged(const Project& project) override;

private:
    ProjectDocument& document;
    Engine& engine;
};
} // namespace beatrix
