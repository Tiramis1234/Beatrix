#include <beatrix/gui/SamplerEditor.h>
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
