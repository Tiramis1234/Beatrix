#pragma once

#include <beatrix/model/Project.h>

#include <juce_core/juce_core.h>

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

    ProjectDocument(); // default Project
    explicit ProjectDocument(Project initial);
    [[nodiscard]] const Project& project() const;
    void modify(const std::function<void(Project&)>& edit); // notifies only if the project changed
    // Notifies only if the project changed. The new project counts as saved: it is opened or created, not edited.
    void replace(Project newProject);
    // True after an edit through modify() that changed the project; false again after markSaved() or replace().
    [[nodiscard]] bool isModified() const;
    void markSaved(); // the project was written to its file
    void addListener(Listener* listener);
    void removeListener(Listener* listener);

private:
    void setProject(Project&& newProject); // stores it and tells the listeners
    void setModified(bool newModified);    // notifies when the flag changes

    Project current;
    bool modified = false;
    juce::ListenerList<Listener> listeners;
};
} // namespace beatrix
