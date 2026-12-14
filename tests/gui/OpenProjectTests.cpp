#include <beatrix/gui/MainComponent.h>
#include <beatrix/model/Project.h>
#include <beatrix/model/ProjectFile.h>

#include <catch2/catch_test_macros.hpp>
#include <juce_gui_basics/juce_gui_basics.h>

#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <utility>
#include <vector>

namespace
{
juce::File projectDirectory()
{
    return juce::File::getSpecialLocation(juce::File::tempDirectory).getChildFile("beatrix-open-tests");
}

juce::File songFile()
{
    return projectDirectory().getChildFile("song.btx");
}

beatrix::Project song()
{
    beatrix::Project project;
    project.setTempo(99.0);
    project.channel(0).setName("From file");
    return project;
}

beatrix::Project songWithMissingSample()
{
    auto project = song();
    const auto missing = projectDirectory().getChildFile("no-such-sample.wav");
    project.channel(0).setSampler({.samplePath = missing.getFullPathName(), .gainDb = 0.0F});
    return project;
}

// Stands in for the open dialog and the disk; the test answers the dialog with a file or a cancel.
struct OpenFixture
{
    beatrix::MainComponent main;
    int dialogs = 0;
    std::function<void(const juce::File&)> pending;
    std::map<juce::String, juce::String> files;
    std::vector<std::pair<juce::File, juce::String>> errors;
    std::vector<juce::StringArray> warnings;

    OpenFixture()
    {
        main.setProjectOpenChooser(
            [this](std::function<void(const juce::File&)> chosen)
            {
                ++dialogs;
                pending = std::move(chosen);
            });
        main.setProjectFileReader(
            [this](const juce::File& file) -> std::optional<juce::String>
            {
                const auto found = files.find(file.getFullPathName());
                if (found == files.end())
                {
                    return std::nullopt;
                }
                return found->second;
            });
        main.setOpenErrorHandler([this](const juce::File& file, const juce::String& error)
                                 { errors.emplace_back(file, error); });
        main.setOpenWarningHandler([this](const juce::StringArray& found) { warnings.push_back(found); });
        add(songFile(), song());
    }

    void add(const juce::File& file, const beatrix::Project& project)
    {
        files[file.getFullPathName()] = beatrix::saveProjectJson(project, file);
    }

    void answer(const juce::File& file)
    {
        REQUIRE(pending != nullptr);
        auto chosen = std::exchange(pending, nullptr);
        chosen(file);
    }

    void open(const juce::File& file)
    {
        main.openProject();
        answer(file);
    }
};

const juce::KeyPress ctrlO{'o', juce::ModifierKeys::commandModifier, 0};

// A key press as the main component's key mappings receive it from the window.
bool press(beatrix::MainComponent& main, const juce::KeyPress& key)
{
    return main.commandManager().getKeyMappings()->keyPressed(key, &main);
}
} // namespace

TEST_CASE("ctrl_o_opens_the_chosen_project")
{
    OpenFixture fixture;

    CHECK(press(fixture.main, ctrlO));
    CHECK(fixture.dialogs == 1);
    fixture.answer(songFile());

    CHECK(fixture.main.document().project() == song());
    CHECK(fixture.main.projectFile() == songFile());
    CHECK(fixture.main.transportBar().projectFileName() == "song.btx");
    CHECK(fixture.errors.empty());
    CHECK(fixture.warnings.empty());
}

TEST_CASE("failed_open_keeps_the_current_project")
{
    OpenFixture fixture;
    fixture.open(songFile());
    const auto broken = projectDirectory().getChildFile("broken.btx");
    fixture.files[broken.getFullPathName()] = "{ \"formatVersion\": 1, ";

    fixture.open(broken);

    CHECK(fixture.main.document().project() == song());
    CHECK(fixture.main.projectFile() == songFile());
    CHECK(fixture.main.transportBar().projectFileName() == "song.btx");
    REQUIRE(fixture.errors.size() == 1);
    CHECK(fixture.errors.front().first == broken);
    CHECK(fixture.errors.front().second.contains("not valid JSON"));
}

TEST_CASE("unreadable_file_reports_an_error")
{
    OpenFixture fixture;
    const auto before = fixture.main.document().project();
    const auto gone = projectDirectory().getChildFile("gone.btx");

    fixture.open(gone);

    CHECK(fixture.main.document().project() == before);
    CHECK(fixture.main.projectFile() == juce::File());
    REQUIRE(fixture.errors.size() == 1);
    CHECK(fixture.errors.front().first == gone);
    CHECK(fixture.errors.front().second == "The file cannot be read");
}

TEST_CASE("cancelled_open_changes_nothing")
{
    OpenFixture fixture;
    const auto before = fixture.main.document().project();

    fixture.open(juce::File());

    CHECK(fixture.main.document().project() == before);
    CHECK(fixture.main.projectFile() == juce::File());
    CHECK(fixture.errors.empty());
}

TEST_CASE("open_warns_about_missing_samples")
{
    OpenFixture fixture;
    fixture.add(songFile(), songWithMissingSample());

    fixture.open(songFile());

    CHECK(fixture.main.document().project() == songWithMissingSample());
    REQUIRE(fixture.warnings.size() == 1);
    REQUIRE(fixture.warnings.front().size() == 1);
    CHECK(fixture.warnings.front().joinIntoString("\n").contains("no-such-sample.wav"));
    CHECK(fixture.errors.empty());
}

TEST_CASE("open_does_not_warn_about_samples_that_exist")
{
    OpenFixture fixture;
    auto project = song();
    const auto kick = juce::File(BEATRIX_KIT_DIR).getChildFile("kick.wav");
    REQUIRE(kick.existsAsFile());
    project.channel(0).setSampler({.samplePath = kick.getFullPathName(), .gainDb = 0.0F});
    fixture.add(songFile(), project);

    fixture.open(songFile());

    CHECK(fixture.main.document().project() == project);
    CHECK(fixture.warnings.empty());
}

TEST_CASE("open_closes_instrument_editors")
{
    OpenFixture fixture;
    auto& tag = dynamic_cast<juce::Button&>(fixture.main.channelRack().instrumentTag(7));
    tag.onClick();
    REQUIRE(fixture.main.instrumentEditorWindow(7) != nullptr);

    fixture.open(songFile());

    CHECK(fixture.main.instrumentEditorWindow(7) == nullptr);
}

TEST_CASE("reopening_reloads_the_samples")
{
    OpenFixture fixture;
    int loadErrors = 0;
    fixture.main.sampleManager().setLoadErrorHandler([&loadErrors](int /*channel*/, const juce::String& /*error*/)
                                                     { ++loadErrors; });
    fixture.add(songFile(), songWithMissingSample());
    fixture.open(songFile());
    fixture.main.sampleManager().finishPendingLoads();
    const int afterFirstOpen = loadErrors;
    REQUIRE(afterFirstOpen > 0);

    fixture.open(songFile());
    fixture.main.sampleManager().finishPendingLoads();

    CHECK(loadErrors > afterFirstOpen);
}

TEST_CASE("open_without_a_chooser_reader_or_handlers_is_safe")
{
    beatrix::MainComponent main;
    const auto before = main.document().project();
    main.openProject(); // no chooser

    main.setProjectOpenChooser([](const std::function<void(const juce::File&)>& chosen) { chosen(songFile()); });
    main.openProject(); // no reader, no error handler
    CHECK(main.document().project() == before);

    main.setProjectFileReader([](const juce::File& file) -> std::optional<juce::String>
                              { return beatrix::saveProjectJson(songWithMissingSample(), file); });
    main.openProject(); // no warning handler

    CHECK(main.document().project() == songWithMissingSample());
}

TEST_CASE("dialog_answer_after_close_is_ignored_on_open")
{
    std::function<void(const juce::File&)> pending;
    int reads = 0;
    auto main = std::make_unique<beatrix::MainComponent>();
    main->setProjectOpenChooser([&pending](std::function<void(const juce::File&)> chosen)
                                { pending = std::move(chosen); });
    main->setProjectFileReader(
        [&reads](const juce::File& /*file*/) -> std::optional<juce::String>
        {
            ++reads;
            return std::nullopt;
        });
    main->openProject();

    main.reset();
    REQUIRE(pending != nullptr);
    pending(songFile());

    CHECK(reads == 0);
}
