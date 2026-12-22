#pragma once

#include <beatrix/model/Project.h>

#include <juce_core/juce_core.h>

#include <deque>
#include <functional>

namespace beatrix
{
// The single entry point for edits. Message thread only; the audio thread gets snapshots through EngineBridge.
class ProjectDocument
{
public:
    class Listener
    {
    public:
        Listener() = default;
        Listener(const Listener&) = default;
        Listener(Listener&&) = default;
        Listener& operator=(const Listener&) = default;
        Listener& operator=(Listener&&) = default;
        virtual ~Listener() = default;
        virtual void projectChanged(const Project& project) = 0;
        // The project became modified or saved (isModified()). Most listeners only need the project.
        virtual void modifiedChanged(bool /*modified*/)
        {
        }
    };

    static constexpr int maxUndoSteps = 100; // older steps are dropped

    ProjectDocument(); // default Project
    explicit ProjectDocument(Project initial);
    [[nodiscard]] const Project& project() const;
    void modify(const std::function<void(Project&)>& edit); // notifies only if the project changed
    // Notifies only if the project changed. The new project counts as saved: it is opened or created, not edited.
    void replace(Project newProject);
    // True after an edit through modify() that changed the project; false again after markSaved() or replace().
    // After undo() or redo() it says whether the project differs from the saved one.
    [[nodiscard]] bool isModified() const;
    void markSaved(); // the project was written to its file
    [[nodiscard]] bool canUndo() const;
    [[nodiscard]] bool canRedo() const;
    bool undo(); // false when there is nothing to undo
    bool redo(); // false when there is nothing to redo
    void beginTransaction();
    void endTransaction(); // closes the outermost transaction as one undo step
    void addListener(Listener* listener);
    void removeListener(Listener* listener);

private:
    void setProject(Project&& newProject); // stores it and tells the listeners
    void setModified(bool newModified);    // notifies when the flag changes
    void addUndoStep(Project before);      // drops the oldest step and every redo step
    // Makes the last project of from the current one and keeps the current one in to.
    void restore(std::deque<Project>& from, std::deque<Project>& to);

    Project current;
    Project saved;                 // as last saved, opened or created
    std::deque<Project> undoStack; // the project from before each step, the oldest first
    std::deque<Project> redoStack; // undone projects, the next one to redo last
    Project beforeTransaction;
    int transactionDepth = 0;
    bool modified = false;
    juce::ListenerList<Listener> listeners;
};
} // namespace beatrix
