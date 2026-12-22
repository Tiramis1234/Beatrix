#include <beatrix/model/ProjectDocument.h>

#include <utility>

namespace beatrix
{
ProjectDocument::ProjectDocument() = default;

ProjectDocument::ProjectDocument(Project initial) : current(std::move(initial)), saved(current)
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
    if (transactionDepth == 0)
    {
        addUndoStep(current);
    }
    setProject(std::move(edited));
    setModified(true);
}

void ProjectDocument::replace(Project newProject)
{
    undoStack.clear();
    redoStack.clear();
    transactionDepth = 0;
    saved = newProject;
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
    saved = current;
    setModified(false);
}

bool ProjectDocument::canUndo() const
{
    return transactionDepth == 0 && !undoStack.empty();
}

bool ProjectDocument::undo()
{
    if (!canUndo())
    {
        return false;
    }
    restore(undoStack, redoStack);
    return true;
}

bool ProjectDocument::canRedo() const
{
    return transactionDepth == 0 && !redoStack.empty();
}

bool ProjectDocument::redo()
{
    if (!canRedo())
    {
        return false;
    }
    restore(redoStack, undoStack);
    return true;
}

void ProjectDocument::beginTransaction()
{
    if (transactionDepth == 0)
    {
        beforeTransaction = current;
    }
    ++transactionDepth;
}

void ProjectDocument::endTransaction()
{
    // A replace() may have closed the transaction already.
    if (transactionDepth == 0)
    {
        return;
    }
    --transactionDepth;
    if (transactionDepth == 0 && current != beforeTransaction)
    {
        addUndoStep(std::move(beforeTransaction));
    }
}

void ProjectDocument::addUndoStep(Project before)
{
    undoStack.push_back(std::move(before));
    if (std::cmp_greater(undoStack.size(), maxUndoSteps))
    {
        undoStack.pop_front();
    }
    redoStack.clear();
}

void ProjectDocument::restore(std::deque<Project>& from, std::deque<Project>& to)
{
    Project target = std::move(from.back());
    from.pop_back();
    to.push_back(current);
    setProject(std::move(target));
    setModified(current != saved);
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
