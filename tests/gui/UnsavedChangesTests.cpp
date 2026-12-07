#include <beatrix/gui/UnsavedChanges.h>
#include <beatrix/model/Project.h>
#include <beatrix/model/ProjectDocument.h>

#include <catch2/catch_test_macros.hpp>

#include <functional>

namespace
{
using beatrix::UnsavedChoice;

// Stands in for the dialog: records that it was asked and answers with the given choice.
struct FakeDialog
{
    beatrix::UnsavedPrompt prompt()
    {
        return [this](const std::function<void(UnsavedChoice)>& answer)
        {
            ++asked;
            answer(choice);
        };
    }

    UnsavedChoice choice = UnsavedChoice::cancel;
    int asked = 0;
};

// Stands in for saving: records the call and reports the given result.
struct FakeSave
{
    beatrix::UnsavedSave save()
    {
        return [this](const std::function<void(bool)>& done)
        {
            ++saves;
            done(succeeds);
        };
    }

    bool succeeds = true;
    int saves = 0;
};

struct Fixture
{
    void edit()
    {
        document.modify([](beatrix::Project& project) { project.setTempo(90.0); });
    }

    // Runs the check; true when the action went ahead.
    bool confirm()
    {
        bool proceeded = false;
        beatrix::confirmDiscardOrSave(document, dialog.prompt(), saving.save(), [&proceeded] { proceeded = true; });
        return proceeded;
    }

    beatrix::ProjectDocument document;
    FakeDialog dialog;
    FakeSave saving;
};
} // namespace

TEST_CASE("unmodified_project_does_not_ask")
{
    Fixture fixture;

    CHECK(fixture.confirm());
    CHECK(fixture.dialog.asked == 0);
    CHECK(fixture.saving.saves == 0);
}

TEST_CASE("cancel_keeps_the_project")
{
    Fixture fixture;
    fixture.edit();
    fixture.dialog.choice = UnsavedChoice::cancel;

    CHECK_FALSE(fixture.confirm());
    CHECK(fixture.dialog.asked == 1);
    CHECK(fixture.saving.saves == 0);
    CHECK(fixture.document.isModified());
}

TEST_CASE("discard_continues")
{
    Fixture fixture;
    fixture.edit();
    fixture.dialog.choice = UnsavedChoice::discard;

    CHECK(fixture.confirm());
    CHECK(fixture.dialog.asked == 1);
    CHECK(fixture.saving.saves == 0);
}

TEST_CASE("save_then_continue")
{
    Fixture fixture;
    fixture.edit();
    fixture.dialog.choice = UnsavedChoice::save;

    CHECK(fixture.confirm());
    CHECK(fixture.saving.saves == 1);
}

TEST_CASE("failed_save_aborts")
{
    Fixture fixture;
    fixture.edit();
    fixture.dialog.choice = UnsavedChoice::save;
    fixture.saving.succeeds = false;

    CHECK_FALSE(fixture.confirm());
    CHECK(fixture.saving.saves == 1);
}

TEST_CASE("answer_that_comes_later_still_decides")
{
    // A real dialog answers after confirmDiscardOrSave has returned.
    beatrix::ProjectDocument document;
    document.modify([](beatrix::Project& project) { project.setTempo(90.0); });
    std::function<void(UnsavedChoice)> pending;
    bool proceeded = false;
    beatrix::confirmDiscardOrSave(
        document, [&pending](const std::function<void(UnsavedChoice)>& answer) { pending = answer; },
        [](const std::function<void(bool)>& done) { done(true); }, [&proceeded] { proceeded = true; });
    REQUIRE_FALSE(proceeded);

    REQUIRE(pending != nullptr);
    pending(UnsavedChoice::discard);

    CHECK(proceeded);
}
