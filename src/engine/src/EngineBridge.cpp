#include <beatrix/engine/EngineBridge.h>

namespace beatrix
{
EngineBridge::EngineBridge(ProjectDocument& document, Engine& engine) : document(document), engine(engine)
{
    engine.setProject(document.project());
    document.addListener(this);
}

EngineBridge::~EngineBridge()
{
    document.removeListener(this);
}

void EngineBridge::projectChanged(const Project& project)
{
    engine.setProject(project);
}
} // namespace beatrix
