#include <beatrix/model/ProjectDocument.h>

#include <catch2/catch_test_macros.hpp>

#include <utility>
#include <vector>

namespace
{
class CountingListener final : public beatrix::ProjectDocument::Listener
{
public:
    void projectChanged(const beatrix::Project& project) override
    {
        ++calls;
        tempo = project.tempo();
    }

    [[nodiscard]] int callCount() const
    {
        return calls;
    }

    [[nodiscard]] double lastTempo() const
    {
        return tempo;
    }

private:
    int calls = 0;
    double tempo = 0.0;
};

class DocumentReadingListener final : public beatrix::ProjectDocument::Listener
{
public:
    explicit DocumentReadingListener(const beatrix::ProjectDocument* documentToRead) : document(documentToRead)
    {
    }

    void projectChanged(const beatrix::Project& /*project*/) override
    {
        tempo = document->project().tempo();
    }

    [[nodiscard]] double tempoInDocument() const
    {
        return tempo;
    }

private:
    const beatrix::ProjectDocument* document;
    double tempo = 0.0;
};

class SelfRemovingListener final : public beatrix::ProjectDocument::Listener
{
public:
    explicit SelfRemovingListener(beatrix::ProjectDocument* documentToLeave) : document(documentToLeave)
    {
    }

    void projectChanged(const beatrix::Project& /*project*/) override
    {
        ++calls;
        document->removeListener(this);
    }

    [[nodiscard]] int callCount() const
    {
        return calls;
    }

private:
    beatrix::ProjectDocument* document;
    int calls = 0;
};

void setTempoTo(beatrix::ProjectDocument& document, double bpm)
{
    document.modify([bpm](beatrix::Project& project) { project.setTempo(bpm); });
}

// Records every change of the modified flag.
class FlagListener final : public beatrix::ProjectDocument::Listener
{
public:
    void projectChanged(const beatrix::Project& /*project*/) override
    {
    }

    void modifiedChanged(bool modified) override
    {
        flags.push_back(modified);
    }

    std::vector<bool> flags;
};

beatrix::Project projectWithTempo(double bpm)
{
    beatrix::Project project;
    project.setTempo(bpm);
    return project;
}
} // namespace

TEST_CASE("default_document_holds_a_default_project")
{
    const beatrix::ProjectDocument document;

    CHECK(document.project() == beatrix::Project());
}

TEST_CASE("document_starts_with_the_given_project")
{
    const beatrix::ProjectDocument document(projectWithTempo(95.5));

    CHECK(document.project() == projectWithTempo(95.5));
}

TEST_CASE("modify_applies_the_edit")
{
    beatrix::ProjectDocument document;

    document.modify([](beatrix::Project& project) { project.channel(2).pattern().setStep(5, true); });

    CHECK(std::as_const(document).project().channel(2).pattern().isStepOn(5));
}

TEST_CASE("modify_notifies_listeners_once")
{
    beatrix::ProjectDocument document;
    CountingListener listener;
    document.addListener(&listener);

    setTempoTo(document, 90.0);

    CHECK(listener.callCount() == 1);
    CHECK(listener.lastTempo() == 90.0);
}

TEST_CASE("modify_without_a_change_does_not_notify")
{
    beatrix::ProjectDocument document;
    CountingListener listener;
    document.addListener(&listener);

    document.modify([](beatrix::Project& /*project*/) {});
    setTempoTo(document, beatrix::Project::defaultTempo);

    CHECK(listener.callCount() == 0);
}

TEST_CASE("replace_notifies_listeners_with_the_new_project")
{
    beatrix::ProjectDocument document;
    CountingListener listener;
    document.addListener(&listener);

    document.replace(projectWithTempo(77.0));

    CHECK(document.project() == projectWithTempo(77.0));
    CHECK(listener.callCount() == 1);
    CHECK(listener.lastTempo() == 77.0);
}

TEST_CASE("replace_with_an_equal_project_does_not_notify")
{
    beatrix::ProjectDocument document(projectWithTempo(77.0));
    CountingListener listener;
    document.addListener(&listener);

    document.replace(projectWithTempo(77.0));

    CHECK(listener.callCount() == 0);
}

TEST_CASE("listener_sees_the_new_project_through_the_document")
{
    beatrix::ProjectDocument document;
    DocumentReadingListener listener(&document);
    document.addListener(&listener);

    setTempoTo(document, 90.0);
    CHECK(listener.tempoInDocument() == 90.0);

    document.replace(projectWithTempo(77.0));
    CHECK(listener.tempoInDocument() == 77.0);
}

TEST_CASE("all_listeners_are_notified")
{
    beatrix::ProjectDocument document;
    CountingListener first;
    CountingListener second;
    document.addListener(&first);
    document.addListener(&second);

    setTempoTo(document, 90.0);

    CHECK(first.callCount() == 1);
    CHECK(second.callCount() == 1);
}

TEST_CASE("removed_listener_is_not_notified")
{
    beatrix::ProjectDocument document;
    CountingListener removed;
    CountingListener kept;
    document.addListener(&removed);
    document.addListener(&kept);

    document.removeListener(&removed);
    setTempoTo(document, 90.0);

    CHECK(removed.callCount() == 0);
    CHECK(kept.callCount() == 1);
}

TEST_CASE("listener_can_remove_itself_during_notification")
{
    beatrix::ProjectDocument document;
    SelfRemovingListener leaving(&document);
    CountingListener staying;
    document.addListener(&leaving);
    document.addListener(&staying);

    setTempoTo(document, 90.0);
    setTempoTo(document, 91.0);

    CHECK(leaving.callCount() == 1);
    CHECK(staying.callCount() == 2);
}

TEST_CASE("new_document_is_not_modified")
{
    const beatrix::ProjectDocument document;

    CHECK_FALSE(document.isModified());
}

TEST_CASE("change_marks_document_modified")
{
    beatrix::ProjectDocument document;

    setTempoTo(document, 90.0);

    CHECK(document.isModified());
}

TEST_CASE("edit_that_changes_nothing_keeps_the_flag")
{
    beatrix::ProjectDocument document;

    setTempoTo(document, beatrix::Project::defaultTempo);

    CHECK_FALSE(document.isModified());
}

TEST_CASE("mark_saved_clears_the_flag")
{
    beatrix::ProjectDocument document;
    setTempoTo(document, 90.0);

    document.markSaved();

    CHECK_FALSE(document.isModified());
}

TEST_CASE("replace_clears_the_flag")
{
    beatrix::ProjectDocument document;
    setTempoTo(document, 90.0);

    SECTION("with_another_project")
    {
        document.replace(projectWithTempo(100.0));
    }

    SECTION("with_an_equal_project")
    {
        document.replace(projectWithTempo(90.0));
    }

    CHECK_FALSE(document.isModified());
}

TEST_CASE("listeners_hear_when_the_flag_changes")
{
    beatrix::ProjectDocument document;
    FlagListener listener;
    document.addListener(&listener);

    setTempoTo(document, 90.0);
    setTempoTo(document, 100.0); // still modified: no news
    document.markSaved();
    document.markSaved(); // still saved: no news
    setTempoTo(document, 110.0);
    document.replace(projectWithTempo(120.0));

    CHECK(listener.flags == std::vector<bool>{true, false, true, false});
    document.removeListener(&listener);
}

TEST_CASE("listeners_that_ignore_the_flag_still_hear_changes")
{
    beatrix::ProjectDocument document;
    CountingListener listener;
    document.addListener(&listener);

    setTempoTo(document, 90.0);
    document.markSaved();

    CHECK(listener.callCount() == 1);
    document.removeListener(&listener);
}
