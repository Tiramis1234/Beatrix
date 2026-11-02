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
    };

    ProjectDocument(); // default Project
    explicit ProjectDocument(Project initial);
    [[nodiscard]] const Project& project() const;
    void modify(const std::function<void(Project&)>& edit); // notifies only if the project changed
    void replace(Project newProject);                       // notifies only if the project changed
    void addListener(Listener* listener);
    void removeListener(Listener* listener);

private:
    Project current;
    juce::ListenerList<Listener> listeners;
};
} // namespace beatrix
