#include <beatrix/gui/AppCommands.h>
#include <beatrix/gui/BeatrixLookAndFeel.h>
#include <beatrix/gui/MainComponent.h>
#include <beatrix/gui/UnsavedChanges.h>
#include <beatrix/model/Project.h>

#include <catch2/catch_test_macros.hpp>
#include <juce_gui_basics/juce_gui_basics.h>

#include <functional>
#include <vector>

namespace
{
using beatrix::CommandId;

const juce::KeyPress ctrlN{'n', juce::ModifierKeys::commandModifier, 0};
const juce::KeyPress ctrlO{'o', juce::ModifierKeys::commandModifier, 0};
const juce::KeyPress ctrlS{'s', juce::ModifierKeys::commandModifier, 0};
const juce::KeyPress ctrlShiftS{'s', juce::ModifierKeys::commandModifier | juce::ModifierKeys::shiftModifier, 0};
const juce::KeyPress ctrlE{'e', juce::ModifierKeys::commandModifier, 0};

// Counts calls of a handler.
struct Counter
{
    std::function<void()> handler()
    {
        return [this] { ++calls; };
    }

    int calls = 0;
};

// Counts how often a file dialog is opened and never answers.
struct ChooserCounter
{
    beatrix::MainComponent::ProjectFileChooser chooser()
    {
        return [this](const std::function<void(const juce::File&)>& /*chosen*/) { ++calls; };
    }

    int calls = 0;
};

// Answers the unsaved changes prompt with the given choice.
struct Prompt
{
    beatrix::UnsavedPrompt prompt()
    {
        return [this](const std::function<void(beatrix::UnsavedChoice)>& answer)
        {
            ++asked;
            answer(choice);
        };
    }

    beatrix::UnsavedChoice choice = beatrix::UnsavedChoice::cancel;
    int asked = 0;
};

beatrix::Project projectWithTempo(double bpm)
{
    beatrix::Project project;
    project.setTempo(bpm);
    return project;
}

void editTempo(beatrix::MainComponent& main, double bpm)
{
    main.document().modify([bpm](beatrix::Project& project) { project.setTempo(bpm); });
}

void run(beatrix::MainComponent& main, CommandId command)
{
    REQUIRE(main.commandManager().invokeDirectly(command, false));
}

std::vector<int> commandsInMenu(const juce::PopupMenu& menu)
{
    std::vector<int> commands;
    for (juce::PopupMenu::MenuItemIterator item(menu); item.next();)
    {
        if (!item.getItem().isSeparator)
        {
            commands.push_back(item.getItem().itemID);
        }
    }
    return commands;
}

int separatorsIn(const juce::PopupMenu& menu)
{
    int separators = 0;
    for (juce::PopupMenu::MenuItemIterator item(menu); item.next();)
    {
        separators += item.getItem().isSeparator ? 1 : 0;
    }
    return separators;
}

juce::String nameOf(beatrix::MainComponent& main, CommandId command)
{
    juce::ApplicationCommandInfo info(command);
    main.getCommandInfo(command, info);
    return info.shortName;
}

bool hasShortcut(beatrix::MainComponent& main, CommandId command, const juce::KeyPress& key)
{
    return main.commandManager().getKeyMappings()->getKeyPressesAssignedToCommand(command).contains(key);
}

juce::String shownFileName(beatrix::MainComponent& main)
{
    auto* label = dynamic_cast<juce::Label*>(main.transportBar().findChildWithID("projectFileName"));
    REQUIRE(label != nullptr);
    return label->getText();
}

void clickTag(beatrix::MainComponent& main, int channel)
{
    auto* tag = dynamic_cast<juce::Button*>(&main.channelRack().instrumentTag(channel));
    REQUIRE(tag != nullptr);
    REQUIRE(tag->onClick != nullptr);
    tag->onClick();
}

// The main component in a window on the desktop, so key presses go through the window like typed keys.
struct WindowFixture
{
    WindowFixture()
    {
        window.setContentNonOwned(&main, true);
        window.addToDesktop(juce::ComponentPeer::windowHasTitleBar);
        window.setVisible(true);
        main.setProjectFileChooser(saveDialog.chooser());
    }

    WindowFixture(const WindowFixture&) = delete;
    WindowFixture& operator=(const WindowFixture&) = delete;
    WindowFixture(WindowFixture&&) = delete;
    WindowFixture& operator=(WindowFixture&&) = delete;

    ~WindowFixture()
    {
        window.clearContentComponent();
    }

    beatrix::MainComponent main;
    juce::DocumentWindow window{"Beatrix", beatrix::colours::graphite, juce::DocumentWindow::closeButton};
    ChooserCounter saveDialog;
};

bool pressIn(juce::Component& component, const juce::KeyPress& key)
{
    auto* peer = component.getPeer();
    REQUIRE(peer != nullptr);
    return peer->handleKeyPress(key);
}
} // namespace

TEST_CASE("menu_bar_has_file_edit_view_and_help")
{
    beatrix::MainComponent main;

    CHECK(main.getMenuBarNames() == juce::StringArray{"File", "Edit", "View", "Help"});
}

TEST_CASE("file_menu_lists_file_commands")
{
    beatrix::MainComponent main;

    const auto menu = main.getMenuForIndex(0, "File");

    CHECK(commandsInMenu(menu) == std::vector<int>{CommandId::newProject, CommandId::openProject,
                                                   CommandId::saveProject, CommandId::saveProjectAs,
                                                   CommandId::exportWav, CommandId::audioSettings, CommandId::quit});
    CHECK(separatorsIn(menu) == 2);
}

TEST_CASE("other_menus_wait_for_their_items")
{
    beatrix::MainComponent main;

    CHECK(commandsInMenu(main.getMenuForIndex(1, "Edit")).empty());
    CHECK(commandsInMenu(main.getMenuForIndex(2, "View")).empty());
    CHECK(commandsInMenu(main.getMenuForIndex(3, "Help")).empty());
}

TEST_CASE("file_commands_have_their_names")
{
    beatrix::MainComponent main;

    CHECK(nameOf(main, CommandId::newProject) == "New");
    CHECK(nameOf(main, CommandId::openProject) == "Open...");
    CHECK(nameOf(main, CommandId::saveProject) == "Save");
    CHECK(nameOf(main, CommandId::saveProjectAs) == "Save As...");
    CHECK(nameOf(main, CommandId::exportWav) == "Export WAV...");
    CHECK(nameOf(main, CommandId::audioSettings) == "Audio settings...");
    CHECK(nameOf(main, CommandId::quit) == "Quit");
}

TEST_CASE("file_commands_have_their_shortcuts")
{
    beatrix::MainComponent main;

    CHECK(hasShortcut(main, CommandId::newProject, ctrlN));
    CHECK(hasShortcut(main, CommandId::openProject, ctrlO));
    CHECK(hasShortcut(main, CommandId::saveProject, ctrlS));
    CHECK(hasShortcut(main, CommandId::saveProjectAs, ctrlShiftS));
    CHECK(hasShortcut(main, CommandId::exportWav, ctrlE));
    CHECK(main.commandManager().getKeyMappings()->getKeyPressesAssignedToCommand(CommandId::audioSettings).isEmpty());
}

TEST_CASE("new_project_loads_the_default_project")
{
    beatrix::MainComponent main;
    main.setNewProjectFactory([] { return projectWithTempo(99.0); });
    editTempo(main, 140.0);

    run(main, CommandId::newProject);

    CHECK(main.document().project().tempo() == 99.0);
    CHECK_FALSE(main.document().isModified());
    CHECK(main.projectFile() == juce::File());
    CHECK(shownFileName(main) == "untitled.btx");
}

TEST_CASE("new_project_asks_about_unsaved_changes")
{
    beatrix::MainComponent main;
    main.setNewProjectFactory([] { return projectWithTempo(99.0); });
    Prompt prompt;
    main.setUnsavedPrompt(prompt.prompt());
    editTempo(main, 140.0);

    prompt.choice = beatrix::UnsavedChoice::cancel;
    run(main, CommandId::newProject);
    CHECK(prompt.asked == 1);
    CHECK(main.document().project().tempo() == 140.0);

    prompt.choice = beatrix::UnsavedChoice::discard;
    run(main, CommandId::newProject);
    CHECK(main.document().project().tempo() == 99.0);
}

TEST_CASE("new_project_closes_instrument_editors")
{
    beatrix::MainComponent main;
    main.setNewProjectFactory([] { return projectWithTempo(99.0); });
    clickTag(main, 0);
    REQUIRE(main.instrumentEditorWindow(0) != nullptr);

    run(main, CommandId::newProject);

    CHECK(main.instrumentEditorWindow(0) == nullptr);
}

TEST_CASE("new_without_a_factory_keeps_the_project")
{
    beatrix::MainComponent main;
    editTempo(main, 140.0);

    run(main, CommandId::newProject);

    CHECK(main.document().project().tempo() == 140.0);
}

TEST_CASE("export_settings_and_quit_call_their_handlers")
{
    beatrix::MainComponent main;
    Counter exports;
    Counter settings;
    Counter quits;
    main.setExportHandler(exports.handler());
    main.setAudioSettingsHandler(settings.handler());
    main.setQuitHandler(quits.handler());

    run(main, CommandId::exportWav);
    run(main, CommandId::audioSettings);
    run(main, CommandId::quit);

    CHECK(exports.calls == 1);
    CHECK(settings.calls == 1);
    CHECK(quits.calls == 1);
}

TEST_CASE("commands_without_handlers_do_nothing")
{
    beatrix::MainComponent main;

    run(main, CommandId::exportWav);
    run(main, CommandId::audioSettings);
    run(main, CommandId::quit);

    CHECK_FALSE(main.document().isModified());
}

TEST_CASE("commands_of_later_issues_are_not_described_or_performed")
{
    beatrix::MainComponent main;
    juce::ApplicationCommandInfo info(CommandId::undo);
    const juce::ApplicationCommandTarget::InvocationInfo invocation(CommandId::undo);

    main.getCommandInfo(CommandId::undo, info);

    CHECK(info.shortName.isEmpty());
    CHECK(info.defaultKeypresses.isEmpty());
    CHECK_FALSE(main.perform(invocation));
}

TEST_CASE("open_and_save_commands_use_the_dialogs")
{
    beatrix::MainComponent main;
    ChooserCounter saveDialog;
    ChooserCounter openDialog;
    main.setProjectFileChooser(saveDialog.chooser());
    main.setProjectOpenChooser(openDialog.chooser());

    run(main, CommandId::saveProject); // untitled: asks for a file
    run(main, CommandId::saveProjectAs);
    run(main, CommandId::openProject);

    CHECK(saveDialog.calls == 2);
    CHECK(openDialog.calls == 1);
}

TEST_CASE("shortcuts_run_their_commands")
{
    WindowFixture fixture;
    Counter exports;
    fixture.main.setExportHandler(exports.handler());
    // Keys reach the main component only when it can take the focus that its children pass up.
    CHECK(fixture.main.getWantsKeyboardFocus());
    fixture.main.grabKeyboardFocus(); // as MainWindow does when it opens

    CHECK(pressIn(fixture.main, ctrlE));
    CHECK(pressIn(fixture.main, ctrlS));
    CHECK(pressIn(fixture.main, ctrlShiftS));

    CHECK(exports.calls == 1);
    CHECK(fixture.saveDialog.calls == 2);
}

TEST_CASE("ctrl_s_saves_from_an_instrument_editor")
{
    WindowFixture fixture;
    clickTag(fixture.main, 0);
    auto* editorWindow = fixture.main.instrumentEditorWindow(0);
    REQUIRE(editorWindow != nullptr);

    CHECK(pressIn(*editorWindow, ctrlS));

    CHECK(fixture.saveDialog.calls == 1);
}

TEST_CASE("ctrl_s_saves_while_typing_the_tempo")
{
    WindowFixture fixture;
    auto* tempo = dynamic_cast<juce::Label*>(fixture.main.transportBar().findChildWithID("tempo"));
    REQUIRE(tempo != nullptr);
    tempo->showEditor();
    auto* typing = tempo->getCurrentTextEditor();
    REQUIRE(typing != nullptr);
    typing->grabKeyboardFocus();
    REQUIRE(typing->hasKeyboardFocus(false));

    CHECK(pressIn(*typing, ctrlS));

    CHECK(fixture.saveDialog.calls == 1);
}

TEST_CASE("transport_bar_has_no_export_or_settings_buttons")
{
    beatrix::MainComponent main;

    CHECK(main.transportBar().findChildWithID("audioSettings") == nullptr);
    CHECK(main.transportBar().findChildWithID("exportWav") == nullptr);
}
