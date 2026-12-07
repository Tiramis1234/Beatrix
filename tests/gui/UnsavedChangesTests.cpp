#include <beatrix/engine/WindowTitle.h>
#include <beatrix/gui/MainComponent.h>
#include <beatrix/gui/UnsavedChanges.h>
#include <beatrix/model/Project.h>
#include <beatrix/model/ProjectDocument.h>

#include <catch2/catch_test_macros.hpp>
#include <juce_gui_basics/juce_gui_basics.h>

#include <functional>
#include <utility>
#include <vector>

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

namespace
{
// Stands in for the save and open dialogs: remembers the callback until the test answers it.
struct PendingChooser
{
    beatrix::MainComponent::ProjectFileChooser chooser()
    {
        return [this](std::function<void(const juce::File&)> chosen)
        {
            ++calls;
            pending = std::move(chosen);
        };
    }

    void answer(const juce::File& file)
    {
        REQUIRE(pending != nullptr);
        auto chosen = std::exchange(pending, nullptr);
        chosen(file);
    }

    int calls = 0;
    std::function<void(const juce::File&)> pending;
};

juce::File projectIn(const juce::String& name)
{
    return juce::File::getSpecialLocation(juce::File::tempDirectory)
        .getChildFile("beatrix-unsaved-tests")
        .getChildFile(name);
}

// The main window's component with fake dialogs, a fake writer and a fake prompt.
struct MainFixture
{
    MainFixture()
    {
        main.setProjectFileChooser(saveChooser.chooser());
        main.setProjectOpenChooser(openChooser.chooser());
        main.setProjectFileWriter(
            [this](const juce::File& /*file*/, const juce::String& /*content*/)
            {
                ++writes;
                return writeSucceeds;
            });
        main.setUnsavedPrompt(dialog.prompt());
        main.setTitleHandler([this](const juce::String& title) { titles.push_back(title); });
    }

    void edit()
    {
        main.document().modify([](beatrix::Project& project) { project.setTempo(project.tempo() + 1.0); });
    }

    // Saves under a name, so a later Save writes without asking.
    void saveAs(const juce::String& name)
    {
        main.saveProjectAs();
        saveChooser.answer(projectIn(name));
    }

    void requestClose()
    {
        main.requestClose([this] { ++closes; });
    }

    beatrix::MainComponent main;
    PendingChooser saveChooser;
    PendingChooser openChooser;
    FakeDialog dialog;
    bool writeSucceeds = true;
    int writes = 0;
    int closes = 0;
    std::vector<juce::String> titles;
};
} // namespace

TEST_CASE("title_shows_star_when_modified")
{
    MainFixture fixture;
    REQUIRE_FALSE(fixture.titles.empty());
    CHECK(fixture.titles.back() == beatrix::windowTitle(false));

    fixture.edit();
    CHECK(fixture.titles.back() == beatrix::windowTitle(true));

    fixture.saveAs("song.btx");
    CHECK(fixture.titles.back() == beatrix::windowTitle(false));
    CHECK_FALSE(fixture.main.document().isModified());
}

TEST_CASE("closing_an_unmodified_project_does_not_ask")
{
    MainFixture fixture;

    fixture.requestClose();

    CHECK(fixture.closes == 1);
    CHECK(fixture.dialog.asked == 0);
}

TEST_CASE("closing_a_modified_project_asks_and_cancel_keeps_it_open")
{
    MainFixture fixture;
    fixture.edit();
    fixture.dialog.choice = UnsavedChoice::cancel;

    fixture.requestClose();

    CHECK(fixture.dialog.asked == 1);
    CHECK(fixture.closes == 0);
    CHECK(fixture.main.document().isModified());
}

TEST_CASE("discard_on_close_closes_without_saving")
{
    MainFixture fixture;
    fixture.edit();
    fixture.dialog.choice = UnsavedChoice::discard;

    fixture.requestClose();

    CHECK(fixture.closes == 1);
    CHECK(fixture.writes == 0);
}

TEST_CASE("save_on_close_writes_the_project_then_closes")
{
    MainFixture fixture;
    fixture.saveAs("song.btx");
    fixture.edit();
    fixture.dialog.choice = UnsavedChoice::save;

    fixture.requestClose();

    CHECK(fixture.writes == 2);
    CHECK(fixture.closes == 1);
    CHECK(fixture.saveChooser.calls == 1); // the project had a name, so no dialog
}

TEST_CASE("failed_save_on_close_keeps_it_open")
{
    MainFixture fixture;
    fixture.saveAs("song.btx");
    fixture.edit();
    fixture.dialog.choice = UnsavedChoice::save;
    fixture.writeSucceeds = false;

    fixture.requestClose();

    CHECK(fixture.closes == 0);
    CHECK(fixture.main.document().isModified());
}

TEST_CASE("untitled_save_on_close_closes_after_save_as")
{
    MainFixture fixture;
    fixture.edit();
    fixture.dialog.choice = UnsavedChoice::save;

    fixture.requestClose();
    REQUIRE(fixture.closes == 0); // the dialog has not answered yet

    fixture.saveChooser.answer(projectIn("new.btx"));

    CHECK(fixture.writes == 1);
    CHECK(fixture.closes == 1);
}

TEST_CASE("cancelled_save_as_on_close_keeps_it_open")
{
    MainFixture fixture;
    fixture.edit();
    fixture.dialog.choice = UnsavedChoice::save;

    fixture.requestClose();
    fixture.saveChooser.answer(juce::File());

    CHECK(fixture.closes == 0);
    CHECK(fixture.writes == 0);
    CHECK(fixture.main.document().isModified());
}

TEST_CASE("open_asks_before_replacing_a_modified_project")
{
    MainFixture fixture;
    fixture.edit();

    fixture.dialog.choice = UnsavedChoice::cancel;
    fixture.main.openProject();
    CHECK(fixture.dialog.asked == 1);
    CHECK(fixture.openChooser.calls == 0);

    fixture.dialog.choice = UnsavedChoice::discard;
    fixture.main.openProject();
    CHECK(fixture.openChooser.calls == 1);
}

TEST_CASE("open_of_an_unmodified_project_does_not_ask")
{
    MainFixture fixture;

    fixture.main.openProject();

    CHECK(fixture.dialog.asked == 0);
    CHECK(fixture.openChooser.calls == 1);
}

TEST_CASE("without_a_prompt_close_goes_ahead")
{
    beatrix::MainComponent main;
    main.document().modify([](beatrix::Project& project) { project.setTempo(90.0); });
    int closes = 0;

    main.requestClose([&closes] { ++closes; });

    CHECK(closes == 1);
}

TEST_CASE("save_on_close_without_a_save_dialog_keeps_it_open")
{
    beatrix::MainComponent main;
    FakeDialog dialog;
    dialog.choice = UnsavedChoice::save;
    main.setUnsavedPrompt(dialog.prompt());
    main.document().modify([](beatrix::Project& project) { project.setTempo(90.0); });
    int closes = 0;

    main.requestClose([&closes] { ++closes; });

    CHECK(closes == 0);
}

namespace
{
// A prompt that keeps its callback, to answer after the component is gone.
struct LatePrompt
{
    beatrix::UnsavedPrompt prompt()
    {
        return [this](const std::function<void(UnsavedChoice)>& answer) { pending = answer; };
    }

    std::function<void(UnsavedChoice)> pending;
};

void editTempo(beatrix::MainComponent& main)
{
    main.document().modify([](beatrix::Project& project) { project.setTempo(90.0); });
}

void openAndForget(LatePrompt& late)
{
    beatrix::MainComponent main;
    PendingChooser openChooser;
    main.setProjectOpenChooser(openChooser.chooser());
    main.setUnsavedPrompt(late.prompt());
    editTempo(main);
    main.openProject();
}

void closeAndForget(LatePrompt& late, int& closes)
{
    beatrix::MainComponent main;
    main.setUnsavedPrompt(late.prompt());
    editTempo(main);
    main.requestClose([&closes] { ++closes; });
}
} // namespace

TEST_CASE("title_handler_set_after_an_edit_shows_the_star")
{
    beatrix::MainComponent main;
    editTempo(main);
    juce::String title;

    main.setTitleHandler([&title](const juce::String& newTitle) { title = newTitle; });

    CHECK(title == beatrix::windowTitle(true));
}

TEST_CASE("discard_answered_after_the_window_is_gone_opens_nothing")
{
    LatePrompt late;
    openAndForget(late);
    REQUIRE(late.pending != nullptr);

    late.pending(UnsavedChoice::discard); // the component that would open is gone

    CHECK(late.pending != nullptr);
}

TEST_CASE("save_answered_after_the_window_is_gone_does_not_close")
{
    LatePrompt late;
    int closes = 0;
    closeAndForget(late, closes);
    REQUIRE(late.pending != nullptr);

    late.pending(UnsavedChoice::save);

    CHECK(closes == 0);
}
