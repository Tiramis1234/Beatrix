#include <beatrix/model/ProjectDocument.h>

#include <utility>

namespace beatrix
{
ProjectDocument::ProjectDocument() = default;

ProjectDocument::ProjectDocument(Project initial) : current(std::move(initial))
{
}

const Project& ProjectDocument::project() const
{
    return current;
}

void ProjectDocument::modify(const std::function<void(Project&)>& edit)
{
    // Edits a copy, so an edit that throws leaves the document unchanged.
    Project edited = current;
    edit(edited);
    replace(std::move(edited));
}

void ProjectDocument::replace(Project newProject)
{
    if (newProject == current)
    {
        return;
    }

    current = std::move(newProject);
    listeners.call([this](Listener& listener) { listener.projectChanged(current); });
}

void ProjectDocument::addListener(Listener* listener)
{
    listeners.add(listener);
}

void ProjectDocument::removeListener(Listener* listener)
{
    listeners.remove(listener);
}
} // namespace beatrix
