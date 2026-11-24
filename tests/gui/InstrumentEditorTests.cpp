#include <beatrix/gui/ChannelRack.h>
#include <beatrix/gui/InstrumentEditor.h>
#include <beatrix/gui/MainComponent.h>
#include <beatrix/gui/SamplerEditor.h>
#include <beatrix/gui/SynthEditor.h>
#include <beatrix/model/InstrumentParams.h>
#include <beatrix/model/Project.h>
#include <beatrix/model/ProjectDocument.h>

#include <catch2/catch_test_macros.hpp>
#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_gui_basics/juce_gui_basics.h>

#include <functional>
#include <utility>
#include <vector>

#include "support/FakeTransport.h"
#include "support/InMemoryFiles.h"

namespace
{
using beatrix::test::openerFor;
using beatrix::test::wavFile;

juce::MemoryBlock silentWav(int frames, double sampleRate)
{
    juce::AudioBuffer<float> audio(1, frames);
    audio.clear();
    return wavFile(audio, sampleRate);
}

beatrix::Project projectWithSample(int channel, const juce::String& path)
{
    beatrix::Project project;
    project.channel(channel).setSampler({.samplePath = path, .gainDb = -3.0F});
    return project;
}

// A file chooser that answers with the given path, or cancels when it is empty.
beatrix::SamplerEditor::FileChooser chooserAnswering(juce::String path, int& asked)
{
    return [path = std::move(path), &asked](const std::function<void(const juce::String&)>& chosen)
    {
        ++asked;
        if (path.isNotEmpty())
        {
            chosen(path);
        }
    };
}

// Runs the button's click handler the way a mouse click does, without the message loop.
void click(juce::Button& button)
{
    REQUIRE(button.onClick != nullptr);
    button.onClick();
}

struct SamplerFixture
{
    explicit SamplerFixture(int channel = 1) : editor(document, channel, transport, openerFor(files()))
    {
        editor.setSize(900, 500);
    }

    static beatrix::test::Files files()
    {
        return {{"snare.wav", silentWav(18522, 44100.0)}, {"kick.wav", silentWav(48000, 48000.0)}};
    }

    beatrix::ProjectDocument document{projectWithSample(1, "snare.wav")};
    beatrix::test::FakeTransport transport;
    beatrix::SamplerEditor editor;
};
} // namespace

TEST_CASE("sampler_editor_shows_the_sample_of_its_channel")
{
    SamplerFixture fixture;

    CHECK(fixture.editor.pathLabel().getText() == "snare.wav");
    CHECK(fixture.editor.infoLabel().getText() == juce::String::fromUTF8("44.1 kHz \xc2\xb7 mono \xc2\xb7 0.42 s"));
    CHECK(fixture.editor.overview().hasSample());
    CHECK(fixture.editor.gainCard().valueText() == "-3.0 dB");
}

TEST_CASE("sampler_editor_without_a_sample_says_so")
{
    beatrix::ProjectDocument document;
    beatrix::test::FakeTransport transport;
    beatrix::SamplerEditor editor(document, 0, transport, openerFor({}));

    CHECK(editor.pathLabel().getText() == "No sample loaded");
    CHECK(editor.infoLabel().getText().isEmpty());
    CHECK_FALSE(editor.overview().hasSample());
}

TEST_CASE("loading_a_sample_sets_the_sample_path")
{
    SamplerFixture fixture;
    int asked = 0;
    fixture.editor.setFileChooser(chooserAnswering("kick.wav", asked));

    click(fixture.editor.loadButton());

    CHECK(asked == 1);
    CHECK(fixture.document.project().channel(1).sampler().samplePath == "kick.wav");
    CHECK(fixture.document.project().channel(1).sampler().gainDb == -3.0F);
    CHECK(fixture.editor.pathLabel().getText() == "kick.wav");
    CHECK(fixture.editor.infoLabel().getText() == juce::String::fromUTF8("48.0 kHz \xc2\xb7 mono \xc2\xb7 1.00 s"));
}

TEST_CASE("cancelling_the_file_chooser_keeps_the_sample")
{
    SamplerFixture fixture;
    int asked = 0;
    fixture.editor.setFileChooser(chooserAnswering("", asked));

    click(fixture.editor.loadButton());

    CHECK(asked == 1);
    CHECK(fixture.document.project().channel(1).sampler().samplePath == "snare.wav");
}

TEST_CASE("changing_gain_updates_the_model")
{
    SamplerFixture fixture;

    fixture.editor.gainCard().slider().setValue(2.5, juce::sendNotificationSync);

    CHECK(fixture.document.project().channel(1).sampler().gainDb == 2.5F);
    CHECK(fixture.document.project().channel(1).sampler().samplePath == "snare.wav");
    CHECK(fixture.document.project().channel(0).sampler() == beatrix::Project{}.channel(0).sampler());
}

TEST_CASE("sampler_editor_follows_changes_made_elsewhere")
{
    SamplerFixture fixture;

    fixture.document.modify([](beatrix::Project& project)
                            { project.channel(1).setSampler({.samplePath = "kick.wav", .gainDb = -12.0F}); });

    CHECK(fixture.editor.pathLabel().getText() == "kick.wav");
    CHECK(fixture.editor.overview().lengthSeconds() == 1.0);
    CHECK(fixture.editor.gainCard().valueText() == "-12.0 dB");
}

TEST_CASE("sampler_preview_plays_its_channel")
{
    SamplerFixture fixture;

    click(fixture.editor.previewButton());

    CHECK(fixture.transport.previewedChannels == std::vector<int>{1});
}

TEST_CASE("sampler_editor_ignores_a_removed_channel")
{
    SamplerFixture fixture(7);
    int asked = 0;
    fixture.editor.setFileChooser(chooserAnswering("kick.wav", asked));

    fixture.document.modify([](beatrix::Project& project) { REQUIRE(project.removeChannel(7)); });
    fixture.editor.gainCard().slider().setValue(2.5, juce::sendNotificationSync);
    click(fixture.editor.loadButton());

    CHECK(fixture.document.project().channelCount() == 7);
}

TEST_CASE("sampler_editor_lays_out_and_paints")
{
    SamplerFixture fixture;

    const auto image = fixture.editor.createComponentSnapshot(fixture.editor.getLocalBounds());

    CHECK(image.getWidth() == 900);
    CHECK(fixture.editor.loadButton().getX() > fixture.editor.pathLabel().getRight());
    CHECK(fixture.editor.previewButton().getX() > fixture.editor.loadButton().getRight());
    CHECK(fixture.editor.overview().getY() > fixture.editor.loadButton().getBottom());
    CHECK(fixture.editor.gainCard().getY() > fixture.editor.overview().getBottom());
    CHECK(fixture.editor.gainCard().getBottom() <= 500);
}

namespace
{
using Parameter = beatrix::SynthEditor::Parameter;

beatrix::Project projectWithSynth(int channel)
{
    beatrix::Project project;
    project.channel(channel).setInstrument(beatrix::InstrumentType::synth);
    project.channel(channel).setSynth({.waveform = beatrix::Waveform::square,
                                       .attackMs = 5.0F,
                                       .decayMs = 180.0F,
                                       .sustain = 0.6F,
                                       .releaseMs = 120.0F,
                                       .cutoffHz = 2400.0F,
                                       .resonance = 0.35F,
                                       .gainDb = -2.0F,
                                       .note = 48});
    return project;
}

struct SynthFixture
{
    explicit SynthFixture(int channel = 2) : editor(document, channel, transport)
    {
        editor.setSize(920, 600);
    }

    [[nodiscard]] const beatrix::SynthParams& synth(int channel = 2) const
    {
        return document.project().channel(channel).synth();
    }

    beatrix::ProjectDocument document{projectWithSynth(2)};
    beatrix::test::FakeTransport transport;
    beatrix::SynthEditor editor;
};
} // namespace

TEST_CASE("synth_editor_shows_the_parameters_of_its_channel")
{
    SynthFixture fixture;
    auto& editor = fixture.editor;

    CHECK(editor.waveformButton(beatrix::Waveform::square).getToggleState());
    CHECK_FALSE(editor.waveformButton(beatrix::Waveform::saw).getToggleState());
    CHECK(editor.noteLabel().getText() == "C3");
    CHECK(editor.card(Parameter::attack).valueText() == "5 ms");
    CHECK(editor.card(Parameter::decay).valueText() == "180 ms");
    CHECK(editor.card(Parameter::sustain).valueText() == "60 %");
    CHECK(editor.card(Parameter::release).valueText() == "120 ms");
    CHECK(editor.card(Parameter::cutoff).valueText() == "2.4 kHz");
    CHECK(editor.card(Parameter::resonance).valueText() == "0.35");
    CHECK(editor.card(Parameter::gain).valueText() == "-2.0 dB");
}

TEST_CASE("changing_synth_parameters_updates_the_model")
{
    SynthFixture fixture;
    auto& editor = fixture.editor;

    click(editor.waveformButton(beatrix::Waveform::triangle));
    editor.card(Parameter::attack).slider().setValue(20.0, juce::sendNotificationSync);
    editor.card(Parameter::decay).slider().setValue(300.0, juce::sendNotificationSync);
    editor.card(Parameter::sustain).slider().setValue(0.25, juce::sendNotificationSync);
    editor.card(Parameter::release).slider().setValue(800.0, juce::sendNotificationSync);
    editor.card(Parameter::cutoff).slider().setValue(500.0, juce::sendNotificationSync);
    editor.card(Parameter::resonance).slider().setValue(0.75, juce::sendNotificationSync);
    editor.card(Parameter::gain).slider().setValue(-6.0, juce::sendNotificationSync);
    click(editor.noteUpButton());
    click(editor.noteUpButton());
    click(editor.noteDownButton());

    const beatrix::SynthParams expected{.waveform = beatrix::Waveform::triangle,
                                        .attackMs = 20.0F,
                                        .decayMs = 300.0F,
                                        .sustain = 0.25F,
                                        .releaseMs = 800.0F,
                                        .cutoffHz = 500.0F,
                                        .resonance = 0.75F,
                                        .gainDb = -6.0F,
                                        .note = 49};
    CHECK(fixture.synth() == expected);
    CHECK(editor.noteLabel().getText() == "C#3");
    CHECK(editor.waveformButton(beatrix::Waveform::triangle).getToggleState());
    CHECK_FALSE(editor.waveformButton(beatrix::Waveform::square).getToggleState());
    CHECK(fixture.document.project().channel(1).synth() == beatrix::SynthParams{});
}

TEST_CASE("every_waveform_button_selects_its_waveform")
{
    SynthFixture fixture;

    for (const auto waveform :
         {beatrix::Waveform::sine, beatrix::Waveform::saw, beatrix::Waveform::square, beatrix::Waveform::triangle})
    {
        click(fixture.editor.waveformButton(waveform));
        CHECK(fixture.synth().waveform == waveform);
    }
}

TEST_CASE("note_buttons_stop_at_the_ends_of_the_midi_range")
{
    SynthFixture fixture;
    fixture.document.modify(
        [](beatrix::Project& project)
        {
            auto synth = project.channel(2).synth();
            synth.note = 127;
            project.channel(2).setSynth(synth);
        });

    click(fixture.editor.noteUpButton());
    CHECK(fixture.synth().note == 127);

    fixture.document.modify(
        [](beatrix::Project& project)
        {
            auto synth = project.channel(2).synth();
            synth.note = 0;
            project.channel(2).setSynth(synth);
        });

    click(fixture.editor.noteDownButton());
    CHECK(fixture.synth().note == 0);
    CHECK(fixture.editor.noteLabel().getText() == "C-1");
}

TEST_CASE("synth_preview_plays_its_channel")
{
    SynthFixture fixture;

    click(fixture.editor.previewButton());

    CHECK(fixture.transport.previewedChannels == std::vector<int>{2});
}

TEST_CASE("synth_editor_follows_changes_made_elsewhere")
{
    SynthFixture fixture;

    fixture.document.modify([](beatrix::Project& project) { project.channel(2).setSynth({}); });

    CHECK(fixture.editor.waveformButton(beatrix::Waveform::saw).getToggleState());
    CHECK(fixture.editor.card(Parameter::cutoff).valueText() == "5.0 kHz");
    CHECK(fixture.editor.noteLabel().getText() == "C3");
}

TEST_CASE("synth_editor_ignores_a_removed_channel")
{
    beatrix::ProjectDocument document{projectWithSynth(7)};
    beatrix::test::FakeTransport transport;
    beatrix::SynthEditor editor(document, 7, transport);

    document.modify([](beatrix::Project& project) { REQUIRE(project.removeChannel(7)); });
    editor.card(Parameter::gain).slider().setValue(-6.0, juce::sendNotificationSync);
    click(editor.waveformButton(beatrix::Waveform::sine));
    click(editor.noteUpButton());

    CHECK(document.project().channelCount() == 7);
    CHECK(editor.noteLabel().getText() == "C3");
}

TEST_CASE("synth_editor_lays_out_and_paints_every_waveform")
{
    SynthFixture fixture;
    auto& editor = fixture.editor;

    std::vector<juce::Image> images;
    for (const auto waveform :
         {beatrix::Waveform::sine, beatrix::Waveform::saw, beatrix::Waveform::square, beatrix::Waveform::triangle})
    {
        click(editor.waveformButton(waveform));
        images.push_back(editor.createComponentSnapshot(editor.getLocalBounds()));
    }

    // The waveform drawing differs between the shapes.
    const auto plot = editor.waveformArea();
    REQUIRE_FALSE(plot.isEmpty());
    int differences = 0;
    for (int x = plot.getX(); x < plot.getRight(); x += 2)
    {
        for (int y = plot.getY(); y < plot.getBottom(); y += 2)
        {
            differences += images.at(0).getPixelAt(x, y) != images.at(2).getPixelAt(x, y) ? 1 : 0;
        }
    }
    CHECK(differences > 0);
    CHECK(editor.previewButton().getRight() <= 920);
    CHECK(editor.card(Parameter::gain).getBottom() <= 600);
    CHECK(editor.card(Parameter::cutoff).getY() > editor.card(Parameter::attack).getBottom());
    CHECK(editor.envelopeArea().getX() > plot.getRight());
}

namespace
{
struct EditorFixture
{
    explicit EditorFixture(int channel = 2) : editor(document, channel, transport)
    {
        editor.setSize(920, 680);
    }

    [[nodiscard]] beatrix::InstrumentType type(int channel = 2) const
    {
        return document.project().channel(channel).instrument();
    }

    beatrix::ProjectDocument document{projectWithSynth(2)};
    beatrix::test::FakeTransport transport;
    beatrix::InstrumentEditor editor;
};
} // namespace

TEST_CASE("instrument_editor_shows_the_view_of_the_channel_type")
{
    EditorFixture synth;
    EditorFixture sampler(1);

    CHECK(synth.editor.nameLabel().getText() == "Channel 3");
    CHECK(synth.editor.synthButton().getToggleState());
    CHECK(synth.editor.synthEditor().isVisible());
    CHECK_FALSE(synth.editor.samplerEditor().isVisible());
    CHECK(sampler.editor.samplerButton().getToggleState());
    CHECK(sampler.editor.samplerEditor().isVisible());
    CHECK_FALSE(sampler.editor.synthEditor().isVisible());
}

TEST_CASE("switching_instrument_type_updates_the_model")
{
    EditorFixture fixture;

    click(fixture.editor.samplerButton());

    CHECK(fixture.type() == beatrix::InstrumentType::sampler);
    CHECK(fixture.editor.samplerEditor().isVisible());
    CHECK_FALSE(fixture.editor.synthEditor().isVisible());
    // The synth settings are kept for when the channel switches back.
    CHECK(fixture.document.project().channel(2).synth() == projectWithSynth(2).channel(2).synth());

    click(fixture.editor.synthButton());

    CHECK(fixture.type() == beatrix::InstrumentType::synth);
    CHECK(fixture.editor.synthEditor().isVisible());
    CHECK(fixture.type(1) == beatrix::InstrumentType::sampler);
}

TEST_CASE("instrument_editor_follows_changes_made_elsewhere")
{
    EditorFixture fixture;

    fixture.document.modify(
        [](beatrix::Project& project)
        {
            REQUIRE(project.channel(2).setName("Bass"));
            project.channel(2).setInstrument(beatrix::InstrumentType::sampler);
        });

    CHECK(fixture.editor.nameLabel().getText() == "Bass");
    CHECK(fixture.editor.samplerButton().getToggleState());
    CHECK_FALSE(fixture.editor.synthButton().getToggleState());
    CHECK(fixture.editor.samplerEditor().isVisible());
}

TEST_CASE("instrument_editor_ignores_a_removed_channel")
{
    beatrix::ProjectDocument document{projectWithSynth(7)};
    beatrix::test::FakeTransport transport;
    beatrix::InstrumentEditor editor(document, 7, transport);

    document.modify([](beatrix::Project& project) { REQUIRE(project.removeChannel(7)); });
    click(editor.samplerButton());

    CHECK(document.project().channelCount() == 7);
    CHECK(editor.synthEditor().isVisible());
}

TEST_CASE("instrument_editor_lays_out_and_paints")
{
    EditorFixture fixture;

    const auto image = fixture.editor.createComponentSnapshot(fixture.editor.getLocalBounds());

    CHECK(image.getHeight() == 680);
    CHECK(fixture.editor.samplerButton().getX() > fixture.editor.nameLabel().getX());
    CHECK(fixture.editor.synthButton().getX() > fixture.editor.samplerButton().getRight() - 1);
    CHECK(fixture.editor.synthEditor().getY() >= fixture.editor.synthButton().getBottom());
    CHECK(fixture.editor.synthEditor().getBounds() == fixture.editor.samplerEditor().getBounds());
    CHECK(fixture.editor.synthEditor().getBottom() == 680);
}

TEST_CASE("instrument_editor_reads_the_sample_from_the_file_system")
{
    const auto missing = juce::File::getSpecialLocation(juce::File::tempDirectory)
                             .getChildFile("beatrix-missing-sample.wav")
                             .getFullPathName();
    beatrix::ProjectDocument document{projectWithSample(0, missing)};
    beatrix::test::FakeTransport transport;
    beatrix::InstrumentEditor editor(document, 0, transport);

    CHECK(editor.samplerEditor().pathLabel().getText() == missing);
    CHECK(editor.samplerEditor().infoLabel().getText() == "Cannot read the file");
}

namespace
{
void clickTag(beatrix::MainComponent& main, int channel)
{
    auto* tag = dynamic_cast<juce::Button*>(&main.channelRack().instrumentTag(channel));
    REQUIRE(tag != nullptr);
    click(*tag);
}
} // namespace

TEST_CASE("clicking_the_instrument_tag_opens_the_editor")
{
    beatrix::MainComponent main;
    REQUIRE(main.instrumentEditorWindow(2) == nullptr);

    clickTag(main, 2);

    auto* window = main.instrumentEditorWindow(2);
    REQUIRE(window != nullptr);
    CHECK(window->isVisible());
    CHECK(window->getName() == "Channel 3");
    auto* editor = dynamic_cast<beatrix::InstrumentEditor*>(window->getContentComponent());
    REQUIRE(editor != nullptr);
    CHECK(editor->channelIndex() == 2);
    CHECK(main.instrumentEditorWindow(1) == nullptr);
}

TEST_CASE("clicking_the_tag_again_reuses_the_open_editor")
{
    beatrix::MainComponent main;

    clickTag(main, 4);
    auto* first = main.instrumentEditorWindow(4);
    clickTag(main, 4);

    CHECK(main.instrumentEditorWindow(4) == first);
}

TEST_CASE("closing_an_editor_window_destroys_it")
{
    beatrix::MainComponent main;
    clickTag(main, 0);
    REQUIRE(main.instrumentEditorWindow(0) != nullptr);

    main.instrumentEditorWindow(0)->closeButtonPressed();

    CHECK(main.instrumentEditorWindow(0) == nullptr);
}

TEST_CASE("editor_preview_plays_through_the_engine")
{
    beatrix::MainComponent main;
    clickTag(main, 0);
    auto* editor = dynamic_cast<beatrix::InstrumentEditor*>(main.instrumentEditorWindow(0)->getContentComponent());
    REQUIRE(editor != nullptr);

    click(editor->samplerEditor().previewButton());

    // The engine stays stopped; the preview does not start the pattern.
    CHECK_FALSE(main.audioHost().engine().isPlaying());
}
