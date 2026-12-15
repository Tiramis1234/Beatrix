#include <beatrix/gui/MainComponent.h>
#include <beatrix/gui/TransportBar.h>
#include <beatrix/model/Project.h>
#include <beatrix/model/ProjectFile.h>

#include <catch2/catch_test_macros.hpp>
#include <juce_gui_basics/juce_gui_basics.h>

#include <functional>
#include <memory>
#include <utility>
#include <vector>

namespace
{
juce::File projectDirectory()
{
    return juce::File::getSpecialLocation(juce::File::tempDirectory).getChildFile("beatrix-save-tests");
}

// Stands in for the save dialog: it remembers the callback, and the test answers it with a file or a cancel.
struct FakeChooser
{
    int calls = 0;
    std::function<void(const juce::File&)> pending;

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
};

// Records every write instead of touching the disk.
struct FakeWriter
{
    struct Write
    {
        juce::File file;
        juce::String content;
    };

    bool succeeds = true;
    std::vector<Write> writes;

    beatrix::MainComponent::ProjectFileWriter writer()
    {
        return [this](const juce::File& file, const juce::String& content)
        {
            writes.push_back({.file = file, .content = content});
            return succeeds;
        };
    }
};

struct SaveFixture
{
    beatrix::MainComponent main;
    FakeChooser chooser;
    FakeWriter writer;
    std::vector<juce::File> errors;

    SaveFixture()
    {
        main.setProjectFileChooser(chooser.chooser());
        main.setProjectFileWriter(writer.writer());
        main.setSaveErrorHandler([this](const juce::File& file) { errors.push_back(file); });
    }

    // Save As answered with the file, as after the user picks it in the dialog.
    void saveAs(const juce::File& file)
    {
        main.saveProjectAs();
        chooser.answer(file);
    }

    [[nodiscard]] juce::String shownFileName()
    {
        auto* label = dynamic_cast<juce::Label*>(main.transportBar().findChildWithID("projectFileName"));
        REQUIRE(label != nullptr);
        return label->getText();
    }
};

const juce::KeyPress ctrlS{'s', juce::ModifierKeys::commandModifier, 0};
const juce::KeyPress ctrlShiftS{'s', juce::ModifierKeys::commandModifier | juce::ModifierKeys::shiftModifier, 0};

// A key press as the main component's key mappings receive it from the window.
bool press(beatrix::MainComponent& main, const juce::KeyPress& key)
{
    return main.commandManager().getKeyMappings()->keyPressed(key, &main);
}
} // namespace

TEST_CASE("save_without_a_file_asks_for_one")
{
    SaveFixture fixture;

    CHECK_FALSE(fixture.main.saveProject());

    CHECK(fixture.chooser.calls == 1);
    CHECK(fixture.writer.writes.empty());
    CHECK(fixture.main.projectFile() == juce::File());
}

TEST_CASE("save_with_a_file_writes_without_asking")
{
    SaveFixture fixture;
    const auto file = projectDirectory().getChildFile("beat.btx");
    fixture.saveAs(file);
    REQUIRE(fixture.writer.writes.size() == 1);
    fixture.main.document().modify([](beatrix::Project& project) { project.setTempo(99.0); });

    CHECK(fixture.main.saveProject());

    CHECK(fixture.chooser.calls == 1);
    REQUIRE(fixture.writer.writes.size() == 2);
    CHECK(fixture.writer.writes.back().file == file);
    CHECK(fixture.writer.writes.back().content == beatrix::saveProjectJson(fixture.main.document().project(), file));
    CHECK(fixture.main.projectFile() == file);
    CHECK(fixture.errors.empty());
}

TEST_CASE("cancelled_save_as_keeps_untitled")
{
    SaveFixture fixture;

    fixture.saveAs(juce::File());

    CHECK(fixture.writer.writes.empty());
    CHECK(fixture.main.projectFile() == juce::File());
    CHECK(fixture.shownFileName() == "untitled.btx");
    CHECK(fixture.errors.empty());
}

TEST_CASE("save_as_adds_the_btx_extension")
{
    SaveFixture fixture;
    const auto chosen = projectDirectory().getChildFile("groove");
    const auto expected = projectDirectory().getChildFile("groove.btx");

    fixture.saveAs(chosen);

    REQUIRE(fixture.writer.writes.size() == 1);
    CHECK(fixture.writer.writes.front().file == expected);
    CHECK(fixture.main.projectFile() == expected);
}

TEST_CASE("failed_write_keeps_the_previous_file")
{
    SaveFixture fixture;
    const auto saved = projectDirectory().getChildFile("saved.btx");
    const auto readOnly = projectDirectory().getChildFile("read-only.btx");
    fixture.saveAs(saved);
    fixture.writer.succeeds = false;

    fixture.saveAs(readOnly);

    REQUIRE(fixture.errors.size() == 1);
    CHECK(fixture.errors.front() == readOnly);
    CHECK(fixture.main.projectFile() == saved);
    CHECK(fixture.shownFileName() == "saved.btx");

    CHECK_FALSE(fixture.main.saveProject());

    REQUIRE(fixture.errors.size() == 2);
    CHECK(fixture.errors.back() == saved);
    CHECK(fixture.main.projectFile() == saved);
}

TEST_CASE("ctrl_s_and_ctrl_shift_s_trigger_save_and_save_as")
{
    SaveFixture fixture;
    const auto file = projectDirectory().getChildFile("keys.btx");
    CHECK(press(fixture.main, ctrlS)); // untitled: asks for a file
    CHECK(fixture.chooser.calls == 1);
    fixture.chooser.answer(file);
    REQUIRE(fixture.writer.writes.size() == 1);

    CHECK(press(fixture.main, ctrlS)); // titled: writes without asking
    CHECK(fixture.chooser.calls == 1);
    CHECK(fixture.writer.writes.size() == 2);

    CHECK(press(fixture.main, ctrlShiftS)); // always asks
    CHECK(fixture.chooser.calls == 2);
    CHECK(fixture.writer.writes.size() == 2);

    CHECK_FALSE(press(fixture.main, juce::KeyPress('s')));
    CHECK_FALSE(press(fixture.main, juce::KeyPress('a', juce::ModifierKeys::commandModifier, 0)));
    CHECK(fixture.chooser.calls == 2);
    CHECK(fixture.writer.writes.size() == 2);
}

TEST_CASE("save_as_shows_the_file_name_in_the_transport_bar")
{
    SaveFixture fixture;
    CHECK(fixture.shownFileName() == "untitled.btx");
    CHECK(fixture.main.transportBar().projectFileName() == "untitled.btx");

    fixture.saveAs(projectDirectory().getChildFile("my song.btx"));

    CHECK(fixture.shownFileName() == "my song.btx");
    CHECK(fixture.main.transportBar().projectFileName() == "my song.btx");
}

TEST_CASE("save_without_a_chooser_or_writer_keeps_untitled")
{
    beatrix::MainComponent main; // nothing injected, as in tests and before Main.cpp sets them

    main.saveProjectAs();
    CHECK_FALSE(main.saveProject());

    FakeChooser chooser;
    main.setProjectFileChooser(chooser.chooser());
    main.saveProjectAs();
    chooser.answer(projectDirectory().getChildFile("nowhere.btx")); // no writer, no error handler

    CHECK(main.projectFile() == juce::File());
    CHECK(main.transportBar().projectFileName() == "untitled.btx");
}

TEST_CASE("dialog_answer_after_close_is_ignored")
{
    FakeChooser chooser;
    FakeWriter writer;
    auto main = std::make_unique<beatrix::MainComponent>();
    main->setProjectFileChooser(chooser.chooser());
    main->setProjectFileWriter(writer.writer());
    main->saveProjectAs();

    main.reset(); // the window closed while the dialog was open
    chooser.answer(projectDirectory().getChildFile("late.btx"));

    CHECK(writer.writes.empty());
}
