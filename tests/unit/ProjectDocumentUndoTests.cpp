#include <beatrix/model/ProjectDocument.h>

#include <catch2/catch_test_macros.hpp>

#include <vector>

namespace
{
// Records what a listener can see in each notification.
class HistoryListener final : public beatrix::ProjectDocument::Listener
{
public:
    explicit HistoryListener(const beatrix::ProjectDocument* documentToRead) : document(documentToRead)
    {
    }

    void projectChanged(const beatrix::Project& project) override
    {
        tempos.push_back(project.tempo());
        couldUndo.push_back(document->canUndo());
        couldRedo.push_back(document->canRedo());
    }

    void modifiedChanged(bool modified) override
    {
        flags.push_back(modified);
    }

    [[nodiscard]] const std::vector<double>& heardTempos() const
    {
        return tempos;
    }

    [[nodiscard]] const std::vector<bool>& heardFlags() const
    {
        return flags;
    }

    [[nodiscard]] const std::vector<bool>& undoStates() const
    {
        return couldUndo;
    }

    [[nodiscard]] const std::vector<bool>& redoStates() const
    {
        return couldRedo;
    }

private:
    const beatrix::ProjectDocument* document;
    std::vector<double> tempos;
    std::vector<bool> couldUndo;
    std::vector<bool> couldRedo;
    std::vector<bool> flags;
};

void setTempoTo(beatrix::ProjectDocument& document, double bpm)
{
    document.modify([bpm](beatrix::Project& project) { project.setTempo(bpm); });
}

beatrix::Project projectWithTempo(double bpm)
{
    beatrix::Project project;
    project.setTempo(bpm);
    return project;
}
} // namespace

TEST_CASE("undo_restores_the_previous_project")
{
    beatrix::ProjectDocument document;
    setTempoTo(document, 90.0);
    setTempoTo(document, 100.0);
    CHECK(document.canUndo());

    CHECK(document.undo());
    CHECK(document.project() == projectWithTempo(90.0));

    CHECK(document.undo());
    CHECK(document.project() == beatrix::Project());
}

TEST_CASE("nothing_to_undo_returns_false")
{
    beatrix::ProjectDocument document(projectWithTempo(95.0));

    CHECK_FALSE(document.canUndo());
    CHECK_FALSE(document.undo());
    CHECK(document.project() == projectWithTempo(95.0));
}

TEST_CASE("redo_reapplies_an_undone_edit")
{
    beatrix::ProjectDocument document;
    setTempoTo(document, 90.0);
    setTempoTo(document, 100.0);
    CHECK_FALSE(document.canRedo());
    CHECK(document.undo());
    CHECK(document.undo());
    CHECK(document.canRedo());

    CHECK(document.redo());
    CHECK(document.project() == projectWithTempo(90.0));

    CHECK(document.redo());
    CHECK(document.project() == projectWithTempo(100.0));
    CHECK_FALSE(document.canRedo());

    // A redone step can be undone again.
    CHECK(document.undo());
    CHECK(document.project() == projectWithTempo(90.0));
}

TEST_CASE("nothing_to_redo_returns_false")
{
    beatrix::ProjectDocument document;
    setTempoTo(document, 90.0);

    CHECK_FALSE(document.canRedo());
    CHECK_FALSE(document.redo());
    CHECK(document.project() == projectWithTempo(90.0));
}

TEST_CASE("new_edit_clears_redo")
{
    beatrix::ProjectDocument document;
    setTempoTo(document, 90.0);
    CHECK(document.undo());

    setTempoTo(document, 100.0);

    CHECK_FALSE(document.canRedo());
    CHECK_FALSE(document.redo());
    CHECK(document.project() == projectWithTempo(100.0));
}

TEST_CASE("unchanged_edit_adds_no_step")
{
    beatrix::ProjectDocument document;
    setTempoTo(document, 90.0);
    CHECK(document.undo());

    setTempoTo(document, beatrix::Project::defaultTempo);

    CHECK_FALSE(document.canUndo());
    CHECK(document.canRedo());
}

TEST_CASE("history_keeps_the_last_100_steps")
{
    beatrix::ProjectDocument document;
    for (int step = 1; step <= 101; ++step)
    {
        setTempoTo(document, 100.0 + step);
    }

    int undone = 0;
    while (document.undo())
    {
        ++undone;
    }

    CHECK(beatrix::ProjectDocument::maxUndoSteps == 100);
    CHECK(undone == 100);
    CHECK(document.project() == projectWithTempo(101.0));
}

TEST_CASE("replace_clears_history")
{
    beatrix::ProjectDocument document;
    setTempoTo(document, 90.0);
    setTempoTo(document, 100.0);
    CHECK(document.undo());

    SECTION("with_another_project")
    {
        document.replace(projectWithTempo(77.0));
    }

    SECTION("with_an_equal_project")
    {
        document.replace(projectWithTempo(90.0));
    }

    CHECK_FALSE(document.canUndo());
    CHECK_FALSE(document.canRedo());
}

TEST_CASE("undo_to_saved_project_is_not_modified")
{
    SECTION("saved_by_the_constructor")
    {
        beatrix::ProjectDocument document(projectWithTempo(95.0));
        setTempoTo(document, 90.0);

        CHECK(document.undo());

        CHECK_FALSE(document.isModified());
    }

    SECTION("saved_by_mark_saved")
    {
        beatrix::ProjectDocument document;
        setTempoTo(document, 90.0);
        document.markSaved();
        setTempoTo(document, 100.0);

        CHECK(document.undo());

        CHECK_FALSE(document.isModified());
    }

    SECTION("saved_by_replace")
    {
        beatrix::ProjectDocument document;
        document.replace(projectWithTempo(77.0));
        setTempoTo(document, 90.0);

        CHECK(document.undo());

        CHECK_FALSE(document.isModified());
    }
}

TEST_CASE("undo_past_a_save_is_modified_and_redo_back_is_not")
{
    beatrix::ProjectDocument document;
    setTempoTo(document, 90.0);
    document.markSaved();

    CHECK(document.undo());
    CHECK(document.isModified());

    CHECK(document.redo());
    CHECK_FALSE(document.isModified());
}

TEST_CASE("transaction_is_one_undo_step")
{
    beatrix::ProjectDocument document;

    document.beginTransaction();
    setTempoTo(document, 90.0);
    CHECK(document.project() == projectWithTempo(90.0));
    CHECK(document.isModified());
    setTempoTo(document, 100.0);
    document.endTransaction();

    CHECK(document.undo());
    CHECK(document.project() == beatrix::Project());
    CHECK_FALSE(document.canUndo());
}

TEST_CASE("nested_transactions_are_one_step")
{
    beatrix::ProjectDocument document;

    document.beginTransaction();
    setTempoTo(document, 90.0);
    document.beginTransaction();
    setTempoTo(document, 100.0);
    document.endTransaction();
    setTempoTo(document, 110.0);
    document.endTransaction();

    CHECK(document.undo());
    CHECK(document.project() == beatrix::Project());
    CHECK_FALSE(document.canUndo());
}

TEST_CASE("surplus_end_transaction_is_ignored")
{
    beatrix::ProjectDocument document;
    setTempoTo(document, 90.0);

    document.endTransaction();
    CHECK(document.undo());
    CHECK(document.project() == beatrix::Project());
    CHECK_FALSE(document.canUndo());

    // The count of open transactions did not go below zero.
    setTempoTo(document, 100.0);
    CHECK(document.undo());
    CHECK(document.project() == beatrix::Project());
}

TEST_CASE("transaction_without_a_net_change_adds_no_step")
{
    beatrix::ProjectDocument document;
    setTempoTo(document, 90.0);
    CHECK(document.undo());

    document.beginTransaction();
    setTempoTo(document, 100.0);
    setTempoTo(document, beatrix::Project::defaultTempo);
    document.endTransaction();

    CHECK_FALSE(document.canUndo());
    CHECK(document.redo());
    CHECK(document.project() == projectWithTempo(90.0));
}

TEST_CASE("undo_and_redo_are_refused_during_a_transaction")
{
    beatrix::ProjectDocument document;
    setTempoTo(document, 90.0);
    setTempoTo(document, 100.0);
    CHECK(document.undo());

    document.beginTransaction();

    CHECK_FALSE(document.canUndo());
    CHECK_FALSE(document.canRedo());
    CHECK_FALSE(document.undo());
    CHECK_FALSE(document.redo());
    CHECK(document.project() == projectWithTempo(90.0));

    document.endTransaction();

    CHECK(document.canUndo());
    CHECK(document.canRedo());
    CHECK(document.redo());
    CHECK(document.project() == projectWithTempo(100.0));
}

TEST_CASE("replace_during_a_transaction_closes_it")
{
    beatrix::ProjectDocument document;
    document.beginTransaction();
    document.beginTransaction();
    setTempoTo(document, 90.0);

    document.replace(projectWithTempo(77.0));
    setTempoTo(document, 100.0);
    setTempoTo(document, 110.0);

    CHECK(document.undo());
    CHECK(document.project() == projectWithTempo(100.0));
    CHECK(document.undo());
    CHECK(document.project() == projectWithTempo(77.0));

    // The control that opened the transaction may still end it.
    document.endTransaction();
    CHECK_FALSE(document.canUndo());
    CHECK(document.canRedo());
}

TEST_CASE("undo_and_redo_notify_listeners")
{
    beatrix::ProjectDocument document;
    setTempoTo(document, 90.0);
    HistoryListener listener(&document);
    document.addListener(&listener);

    CHECK(document.undo());
    CHECK(document.redo());

    CHECK(listener.heardTempos() == std::vector<double>{120.0, 90.0});
    CHECK(listener.heardFlags() == std::vector<bool>{false, true});
    document.removeListener(&listener);
}

TEST_CASE("listener_sees_an_up_to_date_history")
{
    beatrix::ProjectDocument document;
    HistoryListener listener(&document);
    document.addListener(&listener);

    setTempoTo(document, 90.0);
    CHECK(document.undo());
    CHECK(document.redo());
    document.replace(projectWithTempo(77.0));

    CHECK(listener.undoStates() == std::vector<bool>{true, false, true, false});
    CHECK(listener.redoStates() == std::vector<bool>{false, true, false, false});
    document.removeListener(&listener);
}
