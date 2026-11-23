#include <beatrix/engine/SampleLoader.h>
#include <beatrix/gui/BeatrixLookAndFeel.h>
#include <beatrix/gui/InstrumentEditor.h>
#include <beatrix/gui/SamplerEditor.h>
#include <beatrix/model/InstrumentParams.h>
#include <beatrix/model/Project.h>
#include <beatrix/model/ProjectDocument.h>

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>
#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_gui_basics/juce_gui_basics.h>

#include <functional>
#include <memory>
#include <utility>
#include <vector>

#include "support/FakeTransport.h"

namespace
{
using beatrix::InstrumentType;
using beatrix::Waveform;

constexpr int editedChannel = 1;

juce::Component* findById(juce::Component& root, const juce::String& id)
{
    if (root.getComponentID() == id)
    {
        return &root;
    }
    for (auto* child : root.getChildren())
    {
        auto* found = findById(*child, id);
        if (found != nullptr)
        {
            return found;
        }
    }
    return nullptr;
}

// The control with the component ID anywhere below root.
template <typename T>
T& find(juce::Component& root, const juce::String& id)
{
    auto* component = dynamic_cast<T*>(findById(root, id));
    REQUIRE(component != nullptr);
    return *component;
}

void click(juce::Component& root, const juce::String& id)
{
    auto& button = find<juce::Button>(root, id);
    REQUIRE(button.onClick != nullptr);
    button.onClick();
}

// Moves the slider the way a drag does: the change is reported at once.
void drag(juce::Component& root, const juce::String& id, double value)
{
    find<juce::Slider>(root, id).setValue(value, juce::sendNotificationSync);
}

juce::String textOf(juce::Component& root, const juce::String& id)
{
    return find<juce::Label>(root, id).getText();
}

bool isShown(juce::Component& root, const juce::String& id)
{
    return find<juce::Component>(root, id).isVisible();
}

// A mono WAV of 0.42 s at 44.1 kHz with a loud first half.
juce::MemoryBlock kickWav()
{
    juce::AudioBuffer<float> audio(1, 18522);
    audio.clear();
    juce::FloatVectorOperations::fill(audio.getWritePointer(0), 0.75F, 9261);
    juce::MemoryBlock block;
    std::unique_ptr<juce::OutputStream> stream = std::make_unique<juce::MemoryOutputStream>(block, false);
    juce::WavAudioFormat format;
    auto writer = format.createWriterFor(
        stream, juce::AudioFormatWriterOptions{}.withSampleRate(44100.0).withNumChannels(1).withBitsPerSample(24));
    REQUIRE(writer != nullptr);
    REQUIRE(writer->writeFromAudioSampleBuffer(audio, 0, audio.getNumSamples()));
    writer.reset(); // finishes the file
    return block;
}

// Serves kick.wav from memory; any other path cannot be opened.
beatrix::StreamOpener inMemoryKick()
{
    return [kick = std::make_shared<juce::MemoryBlock>(kickWav())](
               const juce::String& path) -> std::unique_ptr<juce::InputStream>
    {
        if (path != "kick.wav")
        {
            return nullptr;
        }
        return std::make_unique<juce::MemoryInputStream>(*kick, false);
    };
}

// A file chooser that picks the given path at once, as if the user chose it; an empty path cancels.
beatrix::SampleChooser choosing(const juce::String& path, int* opened = nullptr)
{
    return [path, opened](const std::function<void(const juce::String&)>& onChosen)
    {
        if (opened != nullptr)
        {
            ++*opened;
        }
        if (path.isNotEmpty())
        {
            onChosen(path);
        }
    };
}

void setChannel(beatrix::ProjectDocument& document, const std::function<void(beatrix::Channel&)>& change)
{
    document.modify([&change](beatrix::Project& project) { change(project.channel(editedChannel)); });
}

const beatrix::Channel& edited(const beatrix::ProjectDocument& document)
{
    return document.project().channel(editedChannel);
}

void makeSynth(beatrix::ProjectDocument& document)
{
    setChannel(document, [](beatrix::Channel& channel) { channel.setInstrument(InstrumentType::synth); });
}

struct ChangeCounter final : beatrix::ProjectDocument::Listener
{
    void projectChanged(const beatrix::Project& /*project*/) override
    {
        ++changes;
    }

    int changes = 0;
};

// An editor for channel 2 ("Snare"), which reads its samples from memory and never opens a real dialog.
struct EditorFixture
{
    EditorFixture()
    {
        setChannel(document, [](beatrix::Channel& channel) { channel.setName("Snare"); });
        editor.setSampleSources(inMemoryKick(), choosing({}));
    }

    beatrix::ProjectDocument document;
    beatrix::test::FakeTransport transport;
    beatrix::InstrumentEditor editor{document, editedChannel, transport};
};

int pixelsOfColour(const juce::Image& image, juce::Colour colour)
{
    int count = 0;
    for (int y = 0; y < image.getHeight(); ++y)
    {
        for (int x = 0; x < image.getWidth(); ++x)
        {
            if (image.getPixelAt(x, y) == colour)
            {
                ++count;
            }
        }
    }
    return count;
}

int accentPixels(juce::Component& component)
{
    return pixelsOfColour(component.createComponentSnapshot(component.getLocalBounds(), false, 1.0F),
                          beatrix::colours::accent);
}

// Every visible control lies inside the editor, has a size, and overlaps no visible sibling.
void checkLayout(juce::Component& parent, juce::Rectangle<int> area)
{
    std::vector<juce::Rectangle<int>> placed;
    for (auto* child : parent.getChildren())
    {
        if (!child->isVisible())
        {
            continue;
        }
        const auto bounds = child->getBoundsInParent();
        INFO(child->getComponentID() << " " << bounds.toString().toStdString());
        CHECK_FALSE(bounds.isEmpty());
        CHECK(area.contains(bounds));
        for (const auto& other : placed)
        {
            CHECK_FALSE(bounds.intersects(other));
        }
        placed.push_back(bounds);
        checkLayout(*child, child->getLocalBounds());
    }
}
} // namespace

TEST_CASE("editor_shows_the_channel_and_its_instrument")
{
    EditorFixture fixture;
    auto& editor = fixture.editor;

    CHECK(editor.channelIndex() == editedChannel);
    CHECK(textOf(editor, "channelName") == "Snare");
    CHECK(find<juce::Button>(editor, "typeSampler").getToggleState());
    CHECK_FALSE(find<juce::Button>(editor, "typeSynth").getToggleState());
    CHECK(isShown(editor, "samplerEditor"));
    CHECK_FALSE(isShown(editor, "synthEditor"));
    CHECK(textOf(editor, "subtitle").startsWith("One-shot"));
    CHECK(editor.getWidth() == beatrix::InstrumentEditor::editorWidth);
    CHECK(editor.getHeight() == beatrix::InstrumentEditor::samplerHeight);
}

TEST_CASE("editor_of_a_synth_channel_shows_the_synth")
{
    beatrix::ProjectDocument document;
    makeSynth(document);
    beatrix::test::FakeTransport transport;

    beatrix::InstrumentEditor editor(document, editedChannel, transport);

    CHECK(find<juce::Button>(editor, "typeSynth").getToggleState());
    CHECK_FALSE(find<juce::Button>(editor, "typeSampler").getToggleState());
    CHECK(isShown(editor, "synthEditor"));
    CHECK_FALSE(isShown(editor, "samplerEditor"));
    CHECK(textOf(editor, "subtitle").startsWith("Monophonic"));
    CHECK(editor.getHeight() == beatrix::InstrumentEditor::synthHeight);
}

TEST_CASE("switching_instrument_type_updates_the_model")
{
    EditorFixture fixture;
    auto& editor = fixture.editor;

    click(editor, "typeSynth");

    CHECK(edited(fixture.document).instrument() == InstrumentType::synth);
    CHECK(isShown(editor, "synthEditor"));
    CHECK_FALSE(isShown(editor, "samplerEditor"));
    CHECK(editor.getHeight() == beatrix::InstrumentEditor::synthHeight);

    click(editor, "typeSampler");

    CHECK(edited(fixture.document).instrument() == InstrumentType::sampler);
    CHECK(isShown(editor, "samplerEditor"));
    CHECK(editor.getHeight() == beatrix::InstrumentEditor::samplerHeight);
    // The other channels keep their instrument.
    CHECK(fixture.document.project().channel(0).instrument() == InstrumentType::sampler);
}

TEST_CASE("loading_a_sample_sets_the_sample_path")
{
    EditorFixture fixture;
    auto& editor = fixture.editor;
    int opened = 0;

    SECTION("a_chosen_file")
    {
        editor.setSampleSources(inMemoryKick(), choosing("kick.wav", &opened));

        click(editor, "loadSample");

        CHECK(opened == 1);
        CHECK(edited(fixture.document).sampler().samplePath == "kick.wav");
        CHECK(textOf(editor, "sampleFile") == "kick.wav");
    }

    SECTION("a_cancelled_chooser")
    {
        editor.setSampleSources(inMemoryKick(), choosing({}, &opened));

        click(editor, "loadSample");

        CHECK(opened == 1);
        CHECK(edited(fixture.document).sampler().samplePath.isEmpty());
    }

    SECTION("a_file_chosen_after_the_editor_is_gone")
    {
        std::function<void(const juce::String&)> pending;
        {
            beatrix::InstrumentEditor gone(fixture.document, editedChannel, fixture.transport);
            gone.setSampleSources(inMemoryKick(), [&pending](const std::function<void(const juce::String&)>& onChosen)
                                  { pending = onChosen; });
            click(gone, "loadSample");
        }

        REQUIRE(pending != nullptr);
        pending("kick.wav"); // the dialog closes after its editor

        CHECK(edited(fixture.document).sampler().samplePath.isEmpty());
    }
}

TEST_CASE("sampler_shows_file_name_and_info")
{
    EditorFixture fixture;
    auto& editor = fixture.editor;
    editor.setBounds(0, 0, beatrix::InstrumentEditor::editorWidth, beatrix::InstrumentEditor::samplerHeight);
    auto& waveform = find<juce::Component>(editor, "sampleWaveform");

    CHECK(textOf(editor, "sampleFile") == "No sample");
    CHECK(textOf(editor, "sampleInfo").isEmpty());
    CHECK(accentPixels(waveform) == 0);

    setChannel(fixture.document,
               [](beatrix::Channel& channel)
               {
                   auto sampler = channel.sampler();
                   sampler.samplePath = "kick.wav";
                   channel.setSampler(sampler);
               });

    CHECK(textOf(editor, "sampleFile") == "kick.wav");
    CHECK(find<juce::Label>(editor, "sampleFile").getTooltip() == "kick.wav");
    CHECK(textOf(editor, "sampleInfo") ==
          juce::String(juce::CharPointer_UTF8("44.1 kHz \xc2\xb7 mono \xc2\xb7 0.42 s")));
    CHECK(textOf(editor, "rulerStart") == "0 ms");
    CHECK(textOf(editor, "rulerEnd") == "420 ms");
    CHECK(accentPixels(waveform) > 0);

    // A loud first half and a silent second half: only the left half has bars.
    const auto image = waveform.createComponentSnapshot(waveform.getLocalBounds(), false, 1.0F);
    const auto halfWidth = waveform.getWidth() / 2;
    CHECK(pixelsOfColour(image.getClippedImage({0, 0, halfWidth - 10, image.getHeight()}), beatrix::colours::accent) >
          0);
    CHECK(pixelsOfColour(image.getClippedImage({halfWidth + 10, 0, halfWidth - 10, image.getHeight()}),
                         beatrix::colours::accent) == 0);
}

TEST_CASE("sampler_reads_a_real_file_by_default")
{
    beatrix::ProjectDocument document;
    const auto kick = juce::File(BEATRIX_KIT_DIR).getChildFile("kick.wav").getFullPathName();
    setChannel(document,
               [&kick](beatrix::Channel& channel)
               {
                   auto sampler = channel.sampler();
                   sampler.samplePath = kick;
                   channel.setSampler(sampler);
               });
    beatrix::test::FakeTransport transport;

    beatrix::InstrumentEditor editor(document, editedChannel, transport);

    CHECK(textOf(editor, "sampleFile") == "kick.wav");
    CHECK(textOf(editor, "sampleInfo").contains("kHz"));
}

TEST_CASE("changing_gain_updates_the_model")
{
    EditorFixture fixture;
    auto& editor = fixture.editor;
    auto& gain = find<juce::Slider>(editor, "samplerGain");
    CHECK(gain.getMinimum() == beatrix::minGainDb);
    CHECK(gain.getMaximum() == beatrix::maxGainDb);
    CHECK(gain.getDoubleClickReturnValue() == 0.0);

    drag(editor, "samplerGain", -3.0);

    CHECK(edited(fixture.document).sampler().gainDb == -3.0F);
    CHECK(textOf(editor, "samplerGainValue") == "-3.0 dB");
    CHECK(fixture.document.project().channel(0).sampler().gainDb == 0.0F);
}

TEST_CASE("changing_synth_parameters_updates_the_model")
{
    EditorFixture fixture;
    makeSynth(fixture.document);
    auto& editor = fixture.editor;

    drag(editor, "attack", 20.0);
    drag(editor, "decay", 300.0);
    drag(editor, "sustain", 0.5);
    drag(editor, "release", 400.0);
    drag(editor, "cutoff", 2400.0);
    drag(editor, "resonance", 0.35);
    drag(editor, "synthGain", -2.0);
    click(editor, "waveformSquare");

    const auto& synth = edited(fixture.document).synth();
    CHECK(synth.attackMs == 20.0F);
    CHECK(synth.decayMs == 300.0F);
    CHECK(synth.sustain == 0.5F);
    CHECK(synth.releaseMs == 400.0F);
    CHECK(synth.cutoffHz == 2400.0F);
    CHECK(synth.resonance == 0.35F);
    CHECK(synth.gainDb == -2.0F);
    CHECK(synth.waveform == Waveform::square);
    CHECK(find<juce::Button>(editor, "waveformSquare").getToggleState());
    CHECK_FALSE(find<juce::Button>(editor, "waveformSaw").getToggleState());

    CHECK(textOf(editor, "attackValue") == "20 ms");
    CHECK(textOf(editor, "decayValue") == "300 ms");
    CHECK(textOf(editor, "sustainValue") == "50 %");
    CHECK(textOf(editor, "releaseValue") == "400 ms");
    CHECK(textOf(editor, "cutoffValue") == "2.4 kHz");
    CHECK(textOf(editor, "resonanceValue") == "0.35");
    CHECK(textOf(editor, "synthGainValue") == "-2.0 dB");

    click(editor, "waveformSine");
    CHECK(edited(fixture.document).synth().waveform == Waveform::sine);
    click(editor, "waveformSaw");
    CHECK(edited(fixture.document).synth().waveform == Waveform::saw);
    click(editor, "waveformTriangle");
    CHECK(edited(fixture.document).synth().waveform == Waveform::triangle);
}

TEST_CASE("synth_controls_cover_the_parameter_ranges")
{
    EditorFixture fixture;
    auto& editor = fixture.editor;
    const beatrix::SynthParams defaults;

    struct Range
    {
        const char* id;
        double minimum;
        double maximum;
        double reset;
    };
    for (const auto& range :
         {Range{"attack", 0.0, 2000.0, defaults.attackMs}, Range{"decay", 0.0, 5000.0, defaults.decayMs},
          Range{"sustain", 0.0, 1.0, defaults.sustain}, Range{"release", 0.0, 5000.0, defaults.releaseMs},
          Range{"cutoff", 20.0, 20000.0, defaults.cutoffHz}, Range{"resonance", 0.0, 1.0, defaults.resonance},
          Range{"synthGain", beatrix::minGainDb, beatrix::maxGainDb, defaults.gainDb}})
    {
        INFO(range.id);
        auto& slider = find<juce::Slider>(editor, range.id);
        CHECK(slider.getMinimum() == range.minimum);
        CHECK(slider.getMaximum() == range.maximum);
        CHECK(slider.getDoubleClickReturnValue() == range.reset);
    }

    // The cutoff is logarithmic: 632 Hz, the geometric middle of 20 Hz and 20 kHz, sits half way along the slider.
    auto& cutoff = find<juce::Slider>(editor, "cutoff");
    CHECK(cutoff.valueToProportionOfLength(632.5) == Catch::Approx(0.5).margin(0.01));
}

TEST_CASE("note_buttons_step_one_semitone")
{
    EditorFixture fixture;
    makeSynth(fixture.document);
    auto& editor = fixture.editor;
    CHECK(textOf(editor, "note") == "C3");

    click(editor, "noteUp");
    CHECK(edited(fixture.document).synth().note == 49);
    CHECK(textOf(editor, "note") == "C#3");

    click(editor, "noteDown");
    click(editor, "noteDown");
    CHECK(edited(fixture.document).synth().note == 47);
    CHECK(textOf(editor, "note") == "B2");
}

TEST_CASE("preview_button_previews_the_channel")
{
    EditorFixture fixture;
    auto& editor = fixture.editor;

    click(editor, "samplerPreview");
    CHECK(fixture.transport.previews == std::vector<int>{editedChannel});

    makeSynth(fixture.document);
    click(editor, "synthPreview");
    CHECK(fixture.transport.previews == std::vector<int>{editedChannel, editedChannel});
    CHECK(fixture.transport.playCalls == 0);
}

TEST_CASE("editor_follows_model_changes")
{
    EditorFixture fixture;
    auto& editor = fixture.editor;
    ChangeCounter counter;
    fixture.document.addListener(&counter);

    setChannel(fixture.document,
               [](beatrix::Channel& channel)
               {
                   channel.setName("Rim");
                   auto sampler = channel.sampler();
                   sampler.gainDb = -12.0F;
                   channel.setSampler(sampler);
                   auto synth = channel.synth();
                   synth.attackMs = 40.0F;
                   synth.decayMs = 250.0F;
                   synth.sustain = 0.25F;
                   synth.releaseMs = 600.0F;
                   synth.cutoffHz = 800.0F;
                   synth.resonance = 0.5F;
                   synth.gainDb = -6.0F;
                   synth.note = 60;
                   synth.waveform = Waveform::triangle;
                   channel.setSynth(synth);
               });

    // Showing the change writes nothing back.
    CHECK(counter.changes == 1);
    CHECK(textOf(editor, "channelName") == "Rim");
    CHECK(find<juce::Slider>(editor, "samplerGain").getValue() == -12.0);
    CHECK(textOf(editor, "samplerGainValue") == "-12.0 dB");
    CHECK(find<juce::Slider>(editor, "attack").getValue() == 40.0);
    CHECK(find<juce::Slider>(editor, "decay").getValue() == 250.0);
    CHECK(find<juce::Slider>(editor, "sustain").getValue() == 0.25);
    CHECK(find<juce::Slider>(editor, "release").getValue() == 600.0);
    CHECK(find<juce::Slider>(editor, "cutoff").getValue() == 800.0);
    CHECK(find<juce::Slider>(editor, "resonance").getValue() == 0.5);
    CHECK(find<juce::Slider>(editor, "synthGain").getValue() == -6.0);
    CHECK(textOf(editor, "cutoffValue") == "800 Hz");
    CHECK(textOf(editor, "note") == "C4");
    CHECK(find<juce::Button>(editor, "waveformTriangle").getToggleState());
    fixture.document.removeListener(&counter);
}

TEST_CASE("editor_ignores_a_channel_the_project_no_longer_has")
{
    beatrix::ProjectDocument document;
    beatrix::test::FakeTransport transport;
    beatrix::InstrumentEditor editor(document, 7, transport);
    const auto shownName = textOf(editor, "channelName");

    document.modify([](beatrix::Project& project) { REQUIRE(project.removeChannel(7)); });
    document.modify([](beatrix::Project& project) { project.channel(0).setName("Kick"); });

    CHECK(textOf(editor, "channelName") == shownName);
}

TEST_CASE("editor_lays_out_every_control_inside_without_overlap")
{
    EditorFixture fixture;
    auto& editor = fixture.editor;

    SECTION("sampler")
    {
        editor.setSize(beatrix::InstrumentEditor::editorWidth, beatrix::InstrumentEditor::samplerHeight);
        checkLayout(editor, editor.getLocalBounds());
    }

    SECTION("synth")
    {
        makeSynth(fixture.document);
        checkLayout(editor, editor.getLocalBounds());
    }
}

TEST_CASE("editor_paints_its_panels")
{
    EditorFixture fixture;
    makeSynth(fixture.document);
    auto& editor = fixture.editor;

    // The parameter cards are panels with an outline, and the shapes are drawn in the accent colour.
    auto& card = find<juce::Component>(editor, "attackCard");
    const auto image = card.createComponentSnapshot(card.getLocalBounds(), false, 1.0F);
    CHECK(image.getPixelAt(card.getWidth() / 2, 4) == beatrix::colours::panel);
    CHECK(image.getPixelAt(card.getWidth() / 2, 0) != beatrix::colours::panel);
    CHECK(accentPixels(find<juce::Component>(editor, "waveformView")) > 0);
    CHECK(accentPixels(find<juce::Component>(editor, "envelopeView")) > 0);
    // The track above the value is dark, as in the mockup.
    CHECK(find<juce::Slider>(editor, "attack").findColour(juce::Slider::backgroundColourId) ==
          beatrix::colours::graphite);

    // The editor draws a line under its header.
    const auto whole = editor.createComponentSnapshot(editor.getLocalBounds(), false, 1.0F);
    CHECK(whole.getPixelAt(editor.getWidth() / 2, beatrix::InstrumentEditor::headerHeight) == beatrix::colours::line);
}
