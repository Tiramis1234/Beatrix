#include <beatrix/gui/BeatrixLookAndFeel.h>
#include <beatrix/gui/ChannelRack.h>
#include <beatrix/gui/InstrumentEditor.h>
#include <beatrix/gui/MainComponent.h>
#include <beatrix/gui/SamplerEditor.h>
#include <beatrix/gui/SynthEditor.h>
#include <beatrix/model/InstrumentParams.h>
#include <beatrix/model/Project.h>
#include <beatrix/model/ProjectDocument.h>

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>
#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_gui_basics/juce_gui_basics.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <functional>
#include <new>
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
    explicit SamplerFixture(int channel = 1) : editor(document, channel, transport, countingOpener())
    {
        editor.setSize(900, 500);
    }

    static beatrix::test::Files files()
    {
        return {{"snare.wav", silentWav(18522, 44100.0)}, {"kick.wav", silentWav(48000, 48000.0)}};
    }

    // Serves files() and counts how often the editor opens a file.
    beatrix::StreamOpener countingOpener()
    {
        return [this, open = openerFor(files())](const juce::String& path)
        {
            ++opens;
            return open(path);
        };
    }

    beatrix::ProjectDocument document{projectWithSample(1, "snare.wav")};
    beatrix::test::FakeTransport transport;
    int opens = 0;
    beatrix::SamplerEditor editor;
};

// Space for a component that a test creates and destroys in place, then overwrites, so a listener the component left
// behind crashes the next notification instead of reading what is left of it. The test keeps the space alive past
// that notification, so the compiler cannot drop the overwrite as a store to a dead object.
template <typename Editor>
struct ClearedSpace
{
    template <typename... Args>
    void createAndDestroy(Args&&... args)
    {
        auto* editor = new (bytes.data()) Editor(std::forward<Args>(args)...);
        editor->~Editor();
        bytes.fill(std::byte{0});
    }

    alignas(Editor) std::array<std::byte, sizeof(Editor)> bytes{};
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

TEST_CASE("sampler_editor_reads_the_sample_only_when_its_path_changes")
{
    SamplerFixture fixture;
    REQUIRE(fixture.opens == 1);

    fixture.editor.gainCard().slider().setValue(1.0, juce::sendNotificationSync);
    CHECK(fixture.opens == 1);

    fixture.document.modify([](beatrix::Project& project)
                            { project.channel(1).setSampler({.samplePath = "kick.wav", .gainDb = 1.0F}); });
    CHECK(fixture.opens == 2);
}

TEST_CASE("sampler_editor_uses_the_mockup_fonts_and_colours")
{
    SamplerFixture fixture;
    auto& editor = fixture.editor;

    CHECK(editor.pathLabel().getFont().getTypefaceName() == beatrix::BeatrixLookAndFeel::monoFontName);
    CHECK(editor.infoLabel().getFont().getTypefaceName() == beatrix::BeatrixLookAndFeel::monoFontName);
    CHECK(editor.pathLabel().getFont().getHeight() == 13.0F);
    CHECK(editor.infoLabel().getFont().getHeight() == 13.0F);
    CHECK(editor.pathLabel().findColour(juce::Label::textColourId) == beatrix::colours::cream);
    CHECK(editor.infoLabel().findColour(juce::Label::textColourId) == beatrix::colours::muted);
    CHECK(editor.infoLabel().getJustificationType() == juce::Justification::centredRight);
    CHECK(editor.previewButton().findColour(juce::TextButton::buttonColourId) == beatrix::colours::cream);
    CHECK(editor.previewButton().findColour(juce::TextButton::textColourOffId) == beatrix::colours::graphite);
}

TEST_CASE("sampler_editor_places_every_part_at_its_mockup_position")
{
    SamplerFixture fixture;
    auto& editor = fixture.editor;

    // 900 x 500 with 20 px padding: a 36 px top row, the waveform, and the gain and pitch cards at the bottom.
    CHECK(editor.previewButton().getBounds() == juce::Rectangle<int>(788, 20, 92, 36));
    CHECK(editor.loadButton().getBounds() == juce::Rectangle<int>(666, 20, 110, 36));
    CHECK(editor.infoLabel().getBounds() == juce::Rectangle<int>(454, 20, 200, 36));
    CHECK(editor.pathLabel().getBounds() == juce::Rectangle<int>(20, 20, 434, 36));
    CHECK(editor.overview().getBounds() == juce::Rectangle<int>(20, 68, 860, 304));
    CHECK(editor.gainCard().getBounds() == juce::Rectangle<int>(20, 384, 424, 96));
    CHECK(editor.pitchCard().getBounds() == juce::Rectangle<int>(456, 384, 424, 96));
}

TEST_CASE("sampler_editor_stops_listening_when_destroyed")
{
    beatrix::ProjectDocument document;
    beatrix::test::FakeTransport transport;

    ClearedSpace<beatrix::SamplerEditor> space;
    space.createAndDestroy(document, 0, transport, openerFor({}));
    document.modify([](beatrix::Project& project) { project.setTempo(90.0); });

    CHECK(document.project().tempo() == 90.0);
}

namespace
{
using Catch::Approx;

// 300 x 100 at (10, 20): the centre line is y = 70 and a full swing reaches y = 20 and y = 120.
const juce::Rectangle<float> plotArea{10.0F, 20.0F, 300.0F, 100.0F};

void checkPoint(juce::Point<float> point, float x, float y)
{
    CHECK(point.x == Approx(x).margin(1e-3));
    CHECK(point.y == Approx(y).margin(1e-3));
}

bool inked(const juce::Image& image, juce::Rectangle<int> area, juce::Colour background)
{
    for (int y = area.getY(); y < area.getBottom(); ++y)
    {
        for (int x = area.getX(); x < area.getRight(); ++x)
        {
            if (image.getPixelAt(x, y) != background)
            {
                return true;
            }
        }
    }
    return false;
}
} // namespace

TEST_CASE("waveform_drawing_spans_three_periods_across_the_area")
{
    const auto points = beatrix::SynthEditor::waveformPoints(beatrix::Waveform::saw, plotArea);

    REQUIRE(points.size() == 193);
    checkPoint(points.at(0), 10.0F, 120.0F); // phase 0 at the bottom
    checkPoint(points.at(32), 60.0F, 70.0F); // half a period: the centre
    checkPoint(points.at(63), 108.4375F, 21.5625F);
    checkPoint(points.at(64), 110.0F, 120.0F); // the next period starts again at the bottom
    checkPoint(points.at(192), 310.0F, 20.0F); // the last point ends the last period at the top
}

TEST_CASE("waveform_drawing_follows_each_shape")
{
    using beatrix::SynthEditor;
    using beatrix::Waveform;
    const auto sine = SynthEditor::waveformPoints(Waveform::sine, plotArea);
    const auto square = SynthEditor::waveformPoints(Waveform::square, plotArea);
    const auto triangle = SynthEditor::waveformPoints(Waveform::triangle, plotArea);

    checkPoint(sine.at(0), 10.0F, 70.0F);
    checkPoint(sine.at(8), 22.5F, 70.0F - (50.0F * std::sqrt(0.5F)));
    checkPoint(sine.at(16), 35.0F, 20.0F);
    checkPoint(sine.at(48), 85.0F, 120.0F);
    checkPoint(square.at(0), 10.0F, 20.0F);
    checkPoint(square.at(31), 58.4375F, 20.0F);
    checkPoint(square.at(32), 60.0F, 120.0F);
    checkPoint(square.at(63), 108.4375F, 120.0F);
    checkPoint(triangle.at(0), 10.0F, 120.0F);
    checkPoint(triangle.at(16), 35.0F, 70.0F);
    checkPoint(triangle.at(32), 60.0F, 20.0F);
    checkPoint(triangle.at(40), 72.5F, 45.0F);
    checkPoint(triangle.at(48), 85.0F, 70.0F);
}

TEST_CASE("envelope_drawing_shares_the_width_by_the_times")
{
    // 400 x 100: attack, decay and release share 70% by their times, at least 4% (16 px) each; sustain gets 30%.
    const juce::Rectangle<float> area{0.0F, 30.0F, 400.0F, 100.0F};
    const beatrix::SynthParams synth{.attackMs = 5.0F, .decayMs = 180.0F, .sustain = 0.6F, .releaseMs = 120.0F};

    const auto points = beatrix::SynthEditor::envelopePoints(synth, area);

    const float decayEnd = 16.0F + (280.0F * 180.0F / 305.0F);
    checkPoint(points.at(0), 0.0F, 130.0F);
    checkPoint(points.at(1), 16.0F, 30.0F);
    checkPoint(points.at(2), decayEnd, 70.0F);
    checkPoint(points.at(3), decayEnd + 120.0F, 70.0F);
    checkPoint(points.at(4), 400.0F, 130.0F);
}

TEST_CASE("envelope_drawing_keeps_short_segments_visible_and_inside_the_area")
{
    const juce::Rectangle<float> area{10.0F, 0.0F, 400.0F, 100.0F};

    // All times zero: every timed segment gets its minimum of 16 px.
    const auto zero = beatrix::SynthEditor::envelopePoints(
        {.attackMs = 0.0F, .decayMs = 0.0F, .sustain = 1.0F, .releaseMs = 0.0F}, area);
    checkPoint(zero.at(1), 26.0F, 0.0F);
    checkPoint(zero.at(2), 42.0F, 0.0F);
    checkPoint(zero.at(3), 162.0F, 0.0F);

    // A long decay pushes the end of sustain past the right edge, where it stops.
    const auto longDecay = beatrix::SynthEditor::envelopePoints(
        {.attackMs = 0.0F, .decayMs = 5000.0F, .sustain = 0.0F, .releaseMs = 0.0F}, area);
    checkPoint(longDecay.at(2), 306.0F, 100.0F);
    checkPoint(longDecay.at(3), 410.0F, 100.0F);
}

TEST_CASE("synth_editor_places_every_part_at_its_mockup_position")
{
    SynthFixture fixture;
    auto& editor = fixture.editor;
    using Rect = juce::Rectangle<int>;

    CHECK(editor.waveformButton(beatrix::Waveform::sine).getBounds() == Rect(20, 20, 90, 40));
    CHECK(editor.waveformButton(beatrix::Waveform::saw).getBounds() == Rect(110, 20, 90, 40));
    CHECK(editor.waveformButton(beatrix::Waveform::square).getBounds() == Rect(200, 20, 90, 40));
    CHECK(editor.waveformButton(beatrix::Waveform::triangle).getBounds() == Rect(290, 20, 90, 40));
    CHECK(editor.previewButton().getBounds() == Rect(808, 20, 92, 40));
    CHECK(editor.noteUpButton().getBounds() == Rect(764, 20, 32, 40));
    CHECK(editor.noteLabel().getBounds() == Rect(712, 20, 52, 40));
    CHECK(editor.noteDownButton().getBounds() == Rect(680, 20, 32, 40));
    CHECK(editor.waveformArea() == Rect(20, 72, 434, 150));
    CHECK(editor.envelopeArea() == Rect(466, 72, 434, 150));
    CHECK(editor.card(Parameter::attack).getBounds() == Rect(20, 234, 211, 96));
    CHECK(editor.card(Parameter::decay).getBounds() == Rect(243, 234, 211, 96));
    CHECK(editor.card(Parameter::sustain).getBounds() == Rect(466, 234, 211, 96));
    CHECK(editor.card(Parameter::release).getBounds() == Rect(689, 234, 211, 96));
    CHECK(editor.card(Parameter::cutoff).getBounds() == Rect(20, 342, 285, 96));
    CHECK(editor.card(Parameter::resonance).getBounds() == Rect(317, 342, 285, 96));
    CHECK(editor.card(Parameter::gain).getBounds() == Rect(614, 342, 285, 96));
}

TEST_CASE("synth_editor_uses_the_mockup_fonts_and_colours")
{
    SynthFixture fixture;
    auto& editor = fixture.editor;

    CHECK(editor.noteLabel().getFont().getTypefaceName() == beatrix::BeatrixLookAndFeel::monoFontName);
    CHECK(editor.noteLabel().getFont().getHeight() == 14.0F);
    CHECK(editor.noteLabel().findColour(juce::Label::textColourId) == beatrix::colours::cream);
    CHECK(editor.noteLabel().getJustificationType() == juce::Justification::centred);
    CHECK(editor.previewButton().findColour(juce::TextButton::buttonColourId) == beatrix::colours::cream);
    CHECK(editor.previewButton().findColour(juce::TextButton::textColourOffId) == beatrix::colours::graphite);
    CHECK(editor.waveformButton(beatrix::Waveform::saw).findColour(juce::TextButton::buttonOnColourId) ==
          beatrix::colours::accent);
    CHECK(editor.waveformButton(beatrix::Waveform::triangle).getButtonText() == "Triangle");
    CHECK(editor.card(Parameter::attack).slider().getMaximum() == 2000.0);
    CHECK(editor.card(Parameter::release).slider().getMaximum() == 5000.0);
    CHECK(editor.card(Parameter::attack).slider().getSkewFactor() < 1.0);
    CHECK(editor.card(Parameter::cutoff).slider().getSkewFactor() < 1.0);
}

TEST_CASE("synth_editor_draws_the_waveform_and_the_envelope")
{
    // The square wave and the envelope (A 5 ms, D 180 ms, S 60 %, R 120 ms) of the fixture at 920 x 600. The waveform
    // plot is (36, 104, 402, 102), centred on y = 155; the envelope plot is (482, 104, 402, 102), sustain at y = 144.8.
    SynthFixture fixture;
    const auto image = fixture.editor.createComponentSnapshot(fixture.editor.getLocalBounds());
    using beatrix::colours::accent;
    using beatrix::colours::graphite;

    CHECK(image.getPixelAt(60, 104) == accent);  // the top of the square
    CHECK(image.getPixelAt(140, 206) == accent); // its bottom
    CHECK(image.getPixelAt(60, 155) == beatrix::colours::line);
    CHECK(image.getPixelAt(37, 155) == beatrix::colours::line); // the centre line starts at the plot
    CHECK(image.getPixelAt(30, 155) == graphite);
    CHECK(image.getPixelAt(60, 130) == graphite);
    CHECK(image.getPixelAt(200, 72) == beatrix::colours::line); // the panel outline
    CHECK(image.getPixelAt(720, 144) == accent);                // the sustain level
    CHECK(image.getPixelAt(720, 120) == graphite);              // above the envelope
    const auto filled = image.getPixelAt(720, 180);             // under it, the filled area
    CHECK(filled != graphite);
    CHECK(filled != accent);
    CHECK(filled.getRed() > graphite.getRed());
}

TEST_CASE("synth_editor_captions_its_drawings")
{
    SynthFixture fixture;
    const auto image = fixture.editor.createComponentSnapshot(fixture.editor.getLocalBounds());

    CHECK(inked(image, {32, 78, 60, 12}, beatrix::colours::graphite)); // "WAVEFORM"
    int brightest = 0;
    for (int x = 32; x < 92; ++x)
    {
        for (int y = 78; y < 90; ++y)
        {
            brightest = std::max(brightest, static_cast<int>(image.getPixelAt(x, y).getRed()));
        }
    }
    CHECK(brightest > static_cast<int>(beatrix::colours::line.getRed()) + 32); // muted, not the outline colour
    CHECK(inked(image, {478, 78, 80, 12}, beatrix::colours::graphite));        // "AMP ENVELOPE"
    CHECK_FALSE(inked(image, {300, 78, 100, 12}, beatrix::colours::graphite));
}

TEST_CASE("synth_editor_stops_listening_when_destroyed")
{
    beatrix::ProjectDocument document;
    beatrix::test::FakeTransport transport;

    ClearedSpace<beatrix::SynthEditor> space;
    space.createAndDestroy(document, 0, transport);
    document.modify([](beatrix::Project& project) { project.setTempo(90.0); });

    CHECK(document.project().tempo() == 90.0);
}

TEST_CASE("instrument_editor_explains_how_each_instrument_plays")
{
    EditorFixture synth;
    EditorFixture sampler(1);

    CHECK(synth.editor.hintLabel().getText() ==
          juce::String::fromUTF8("Monophonic \xc2\xb7 gate = one step \xc2\xb7 a retrigger restarts the envelope"));
    CHECK(sampler.editor.hintLabel().getText() ==
          juce::String::fromUTF8("One-shot \xc2\xb7 a retrigger cuts the previous voice"));
}

TEST_CASE("instrument_editor_uses_the_mockup_fonts_and_colours")
{
    EditorFixture fixture;
    auto& editor = fixture.editor;

    CHECK(editor.nameLabel().getFont().getTypefaceName() == beatrix::BeatrixLookAndFeel::uiFontName);
    CHECK(editor.nameLabel().getFont().isBold());
    CHECK(editor.nameLabel().getFont().getHeight() == 18.0F);
    CHECK(editor.nameLabel().findColour(juce::Label::textColourId) == beatrix::colours::cream);
    CHECK(editor.hintLabel().getFont().getTypefaceName() == beatrix::BeatrixLookAndFeel::monoFontName);
    CHECK(editor.hintLabel().getFont().getHeight() == 11.0F);
    CHECK(editor.hintLabel().findColour(juce::Label::textColourId) == beatrix::colours::muted);
    CHECK(editor.hintLabel().getJustificationType() == juce::Justification::centredRight);
}

TEST_CASE("instrument_editor_switch_buttons_use_the_mockup_colours")
{
    EditorFixture fixture;
    auto& editor = fixture.editor;

    for (auto* button : {&editor.samplerButton(), &editor.synthButton()})
    {
        CHECK(button->findColour(juce::TextButton::buttonOnColourId) == beatrix::colours::line);
        CHECK(button->findColour(juce::TextButton::textColourOffId) == beatrix::colours::muted);
        CHECK(button->findColour(juce::TextButton::textColourOnId) == beatrix::colours::cream);
    }
}

TEST_CASE("instrument_editor_places_every_part_at_its_mockup_position")
{
    EditorFixture fixture;
    auto& editor = fixture.editor;
    using Rect = juce::Rectangle<int>;

    // A 56 px header with 20 px side padding: the name, the two switch buttons centred vertically, then the hint.
    CHECK(editor.nameLabel().getBounds() == Rect(20, 0, 160, 56));
    CHECK(editor.samplerButton().getBounds() == Rect(180, 17, 80, 22));
    CHECK(editor.synthButton().getBounds() == Rect(260, 17, 80, 22));
    CHECK(editor.hintLabel().getBounds() == Rect(340, 0, 560, 56));
    CHECK(editor.samplerEditor().getBounds() == Rect(0, 56, 920, 624));
    CHECK(editor.synthEditor().getBounds() == Rect(0, 56, 920, 624));
}

TEST_CASE("instrument_editor_paints_a_panel_with_a_line_below_the_header")
{
    EditorFixture fixture;

    const auto image = fixture.editor.createComponentSnapshot(fixture.editor.getLocalBounds());

    CHECK(image.getPixelAt(5, 30) == beatrix::colours::panel);
    CHECK(image.getPixelAt(5, 100) == beatrix::colours::panel);
    CHECK(image.getPixelAt(5, 55) == beatrix::colours::line);
    CHECK(image.getPixelAt(500, 55) == beatrix::colours::line);
    CHECK(image.getPixelAt(915, 55) == beatrix::colours::line);
    CHECK(image.getPixelAt(5, 54) == beatrix::colours::panel);
}

TEST_CASE("instrument_editor_stops_listening_when_destroyed")
{
    beatrix::ProjectDocument document;
    beatrix::test::FakeTransport transport;

    ClearedSpace<beatrix::InstrumentEditor> space;
    space.createAndDestroy(document, 0, transport);
    document.modify([](beatrix::Project& project) { project.setTempo(90.0); });

    CHECK(document.project().tempo() == 90.0);
}

TEST_CASE("an_editor_window_fits_its_editor")
{
    beatrix::MainComponent main;

    clickTag(main, 3);

    auto* content = main.instrumentEditorWindow(3)->getContentComponent();
    REQUIRE(content != nullptr);
    CHECK(content->getWidth() == 920);
    CHECK(content->getHeight() == 680);
}

TEST_CASE("clicking_the_tag_of_an_open_editor_brings_it_to_the_front")
{
    beatrix::MainComponent main;
    clickTag(main, 4);
    clickTag(main, 5);
    auto& desktop = juce::Desktop::getInstance();
    REQUIRE(desktop.getComponent(desktop.getNumComponents() - 1) == main.instrumentEditorWindow(5));

    clickTag(main, 4);

    CHECK(desktop.getComponent(desktop.getNumComponents() - 1) == main.instrumentEditorWindow(4));
}
