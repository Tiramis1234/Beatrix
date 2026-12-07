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
    if (edited == current)
    {
        return;
    }
    setProject(std::move(edited));
    setModified(true);
}

void ProjectDocument::replace(Project newProject)
{
    if (newProject != current)
    {
        setProject(std::move(newProject));
    }
    setModified(false);
}

bool ProjectDocument::isModified() const
{
    return modified;
}

void ProjectDocument::markSaved()
{
    setModified(false);
}

void ProjectDocument::setProject(Project&& newProject)
{
    current = std::move(newProject);
    listeners.call([this](Listener& listener) { listener.projectChanged(current); });
}

void ProjectDocument::setModified(bool newModified)
{
    if (newModified == modified)
    {
        return;
    }
    modified = newModified;
    listeners.call([newModified](Listener& listener) { listener.modifiedChanged(newModified); });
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
