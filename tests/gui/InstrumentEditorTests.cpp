#include <beatrix/engine/SampleLoader.h>
#include <beatrix/gui/BeatrixLookAndFeel.h>
#include <beatrix/gui/InstrumentEditor.h>
#include <beatrix/gui/SamplerEditor.h>
#include <beatrix/gui/SynthEditor.h>
#include <beatrix/gui/SynthShapes.h>
#include <beatrix/model/InstrumentParams.h>
#include <beatrix/model/Project.h>
#include <beatrix/model/ProjectDocument.h>

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>
#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_gui_basics/juce_gui_basics.h>

#include <cstddef>
#include <functional>
#include <memory>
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

juce::Rectangle<int> boundsOf(juce::Component& root, const juce::String& id)
{
    return find<juce::Component>(root, id).getBounds();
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

// Serves kick.wav from memory and counts how often anything is opened; any other path cannot be opened.
beatrix::StreamOpener inMemoryKick(int* opens = nullptr)
{
    return [kick = std::make_shared<juce::MemoryBlock>(kickWav()),
            opens](const juce::String& path) -> std::unique_ptr<juce::InputStream>
    {
        if (opens != nullptr)
        {
            ++*opens;
        }
        if (path != "kick.wav")
        {
            return nullptr;
        }
        return std::make_unique<juce::MemoryInputStream>(*kick, false);
    };
}

// A file chooser that answers at once with the path, as if the user chose it; an empty path is a cancel.
beatrix::SampleChooser choosing(const juce::String& path, int* opened = nullptr)
{
    return [path, opened](const std::function<void(const juce::String&)>& onChosen)
    {
        if (opened != nullptr)
        {
            ++*opened;
        }
        onChosen(path);
    };
}

// A chooser that keeps the callback, to answer after the editor has gone.
beatrix::SampleChooser keeping(std::function<void(const juce::String&)>& pending)
{
    return [&pending](const std::function<void(const juce::String&)>& onChosen) { pending = onChosen; };
}

void setChannel(beatrix::ProjectDocument& document, const std::function<void(beatrix::Channel&)>& change)
{
    document.modify([&change](beatrix::Project& project) { change(project.channel(editedChannel)); });
}

void setSamplePath(beatrix::ProjectDocument& document, const juce::String& path)
{
    setChannel(document,
               [&path](beatrix::Channel& channel)
               {
                   auto sampler = channel.sampler();
                   sampler.samplePath = path;
                   channel.setSampler(sampler);
               });
}

void setSamplerGain(beatrix::ProjectDocument& document, float gainDb)
{
    setChannel(document,
               [gainDb](beatrix::Channel& channel)
               {
                   auto sampler = channel.sampler();
                   sampler.gainDb = gainDb;
                   channel.setSampler(sampler);
               });
}

void setSynth(beatrix::ProjectDocument& document, const beatrix::SynthParams& params)
{
    setChannel(document, [&params](beatrix::Channel& channel) { channel.setSynth(params); });
}

void rename(beatrix::ProjectDocument& document, const juce::String& name)
{
    setChannel(document, [&name](beatrix::Channel& channel) { channel.setName(name); });
}

void makeSynth(beatrix::ProjectDocument& document)
{
    setChannel(document, [](beatrix::Channel& channel) { channel.setInstrument(InstrumentType::synth); });
}

void removeLastChannel(beatrix::ProjectDocument& document)
{
    document.modify([](beatrix::Project& project) { REQUIRE(project.removeChannel(project.channelCount() - 1)); });
}

const beatrix::Channel& edited(const beatrix::ProjectDocument& document)
{
    return document.project().channel(editedChannel);
}

// Synth parameters that differ from the defaults in every field.
beatrix::SynthParams changedSynth()
{
    beatrix::SynthParams synth;
    synth.attackMs = 40.0F;
    synth.decayMs = 250.0F;
    synth.sustain = 0.25F;
    synth.releaseMs = 600.0F;
    synth.cutoffHz = 800.0F;
    synth.resonance = 0.5F;
    synth.gainDb = -6.0F;
    synth.note = 60;
    synth.waveform = Waveform::triangle;
    return synth;
}

struct ChangeCounter final : beatrix::ProjectDocument::Listener
{
    void projectChanged(const beatrix::Project& /*project*/) override
    {
        ++changes;
    }

    int changes = 0;
};

// Counts repaint requests through a cached image. The component owns the image, so this object is never deleted here.
struct RepaintCounter final : juce::CachedComponentImage
{
    explicit RepaintCounter(int& repaints) : repaints_(&repaints)
    {
    }

    void paint(juce::Graphics& /*g*/) override
    {
    }

    bool invalidateAll() override
    {
        ++(*repaints_);
        return true;
    }

    bool invalidate(const juce::Rectangle<int>& /*area*/) override
    {
        ++(*repaints_);
        return true;
    }

    void releaseResources() override
    {
    }

    int* repaints_;
};

// Installing a cached image repaints the component once, so the counter starts from zero afterwards.
void countRepaints(juce::Component& component, int& repaints)
{
    component.setCachedComponentImage(new RepaintCounter(repaints));
    repaints = 0;
}

// An editor for channel 2 ("Snare"), which reads its samples from memory and never opens a real dialog.
struct EditorFixture
{
    EditorFixture()
    {
        rename(document, "Snare");
        editor.setSampleSources(inMemoryKick(), choosing({}));
    }

    beatrix::ProjectDocument document;
    beatrix::test::FakeTransport transport;
    beatrix::InstrumentEditor editor{document, editedChannel, transport};
};

// Sets the working directory for one test and restores it afterwards.
struct WorkingDirectory
{
    explicit WorkingDirectory(const juce::File& directory)
    {
        REQUIRE(directory.setAsCurrentWorkingDirectory());
    }

    WorkingDirectory(const WorkingDirectory&) = delete;
    WorkingDirectory& operator=(const WorkingDirectory&) = delete;
    WorkingDirectory(WorkingDirectory&&) = delete;
    WorkingDirectory& operator=(WorkingDirectory&&) = delete;

    ~WorkingDirectory()
    {
        previous.setAsCurrentWorkingDirectory();
    }

    juce::File previous = juce::File::getCurrentWorkingDirectory();
};

juce::Image snapshotOf(juce::Component& component)
{
    return component.createComponentSnapshot(component.getLocalBounds(), false, 1.0F);
}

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
    return pixelsOfColour(snapshotOf(component), beatrix::colours::accent);
}

// Every visible control lies inside its parent, has a size, and overlaps no visible sibling.
void checkLayout(juce::Component& parent)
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
        CHECK(parent.getLocalBounds().contains(bounds));
        for (const auto& other : placed)
        {
            CHECK_FALSE(bounds.intersects(other));
        }
        placed.push_back(bounds);
        checkLayout(*child);
    }
}

void checkLabelStyle(juce::Component& root, const juce::String& id, const char* typeface, float height, bool bold,
                     juce::Colour colour, juce::Justification justification)
{
    INFO(id);
    auto& label = find<juce::Label>(root, id);
    CHECK(label.getFont().getTypefaceName() == typeface);
    CHECK(label.getFont().getHeight() == height);
    CHECK(label.getFont().isBold() == bold);
    CHECK(label.findColour(juce::Label::textColourId) == colour);
    CHECK(label.getJustificationType() == justification);
}

void checkSmallMutedLabel(juce::Component& root, const juce::String& id, juce::Justification justification)
{
    checkLabelStyle(root, id, beatrix::BeatrixLookAndFeel::monoFontName, 11.0F, false, beatrix::colours::muted,
                    justification);
}

void checkCaption(juce::Component& root, const juce::String& id, juce::Justification justification)
{
    checkLabelStyle(root, id, beatrix::BeatrixLookAndFeel::monoFontName, 10.0F, false, beatrix::colours::muted,
                    justification);
}

void checkCreamButton(juce::Component& root, const juce::String& id)
{
    INFO(id);
    auto& button = find<juce::Button>(root, id);
    CHECK(button.findColour(juce::TextButton::buttonColourId) == beatrix::colours::cream);
    CHECK(button.findColour(juce::TextButton::textColourOffId) == beatrix::colours::graphite);
}

// The slider's range, its double-click value and the value half way along it.
void checkSlider(juce::Component& root, const juce::String& id, double minimum, double maximum, double reset,
                 double middle)
{
    INFO(id);
    auto& slider = find<juce::Slider>(root, id);
    CHECK(slider.getMinimum() == minimum);
    CHECK(slider.getMaximum() == maximum);
    CHECK(slider.isDoubleClickReturnEnabled());
    CHECK(slider.getDoubleClickReturnValue() == reset);
    CHECK(slider.valueToProportionOfLength(middle) == Catch::Approx(0.5));
}

void checkCard(juce::Component& root, const juce::String& id, juce::Rectangle<int> expected)
{
    INFO(id);
    CHECK(boundsOf(root, id + "Card") == expected);
}

// The stage name sits under the middle of its stage, just below the shape.
void checkStageName(beatrix::EnvelopeView& view, const beatrix::SynthParams& params, const juce::String& id,
                    std::size_t stage)
{
    INFO(id);
    const auto area = view.shapeArea();
    const auto corners = beatrix::envelopePoints(params);
    const float centre = area.getX() + ((corners.at(stage).x + corners.at(stage + 1).x) / 2.0F * area.getWidth());
    const juce::Rectangle<float> expected(centre - 7.0F, area.getBottom(), 14.0F, 14.0F);
    CHECK(boundsOf(view, id) == expected.toNearestInt());
}

void checkStageNames(beatrix::EnvelopeView& view, const beatrix::SynthParams& params)
{
    checkStageName(view, params, "stageAttack", 0);
    checkStageName(view, params, "stageDecay", 1);
    checkStageName(view, params, "stageSustain", 2);
    checkStageName(view, params, "stageRelease", 3);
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
    CHECK(fixture.document.project().channel(0).instrument() == InstrumentType::sampler);
}

TEST_CASE("header_labels_use_the_mockup_fonts")
{
    EditorFixture fixture;
    using beatrix::BeatrixLookAndFeel;

    checkLabelStyle(fixture.editor, "channelName", BeatrixLookAndFeel::uiFontName, 18.0F, true, beatrix::colours::cream,
                    juce::Justification::centredLeft);
    checkSmallMutedLabel(fixture.editor, "subtitle", juce::Justification::centredRight);
}

TEST_CASE("sampler_labels_use_the_mockup_fonts")
{
    EditorFixture fixture;
    auto& editor = fixture.editor;

    checkLabelStyle(editor, "sampleFile", beatrix::BeatrixLookAndFeel::monoFontName, 14.0F, true,
                    beatrix::colours::cream, juce::Justification::centredLeft);
    checkSmallMutedLabel(editor, "sampleInfo", juce::Justification::centredRight);
    checkSmallMutedLabel(editor, "rulerStart", juce::Justification::centredLeft);
    checkSmallMutedLabel(editor, "rulerEnd", juce::Justification::centredRight);
    checkCreamButton(editor, "samplerPreview");
}

TEST_CASE("synth_labels_use_the_mockup_fonts")
{
    EditorFixture fixture;
    auto& editor = fixture.editor;

    checkLabelStyle(editor, "note", beatrix::BeatrixLookAndFeel::monoFontName, 14.0F, true, beatrix::colours::cream,
                    juce::Justification::centred);
    checkCaption(editor, "noteCaption", juce::Justification::centredRight);
    checkCaption(editor, "envelopeCaption", juce::Justification::centredLeft);
    checkCaption(editor, "filterCaption", juce::Justification::centredLeft);
    checkCaption(editor, "waveformViewCaption", juce::Justification::centredLeft);
    checkCaption(editor, "envelopeViewCaption", juce::Justification::centredLeft);
    checkCaption(editor, "stageAttack", juce::Justification::centred);
    checkCreamButton(editor, "synthPreview");
}

TEST_CASE("synth_captions_name_the_sections")
{
    EditorFixture fixture;
    auto& editor = fixture.editor;

    CHECK(textOf(editor, "noteCaption") == "Note");
    CHECK(textOf(editor, "envelopeCaption") == "ENVELOPE");
    CHECK(textOf(editor, "filterCaption") == juce::String(juce::CharPointer_UTF8("FILTER \xc2\xb7 OUTPUT")));
    CHECK(textOf(editor, "envelopeViewCaption") == "AMP ENVELOPE");
    CHECK(textOf(editor, "waveformViewCaption") == juce::String(juce::CharPointer_UTF8("WAVEFORM \xc2\xb7 SAW")));
    CHECK(textOf(editor, "stageAttack") == "A");
    CHECK(textOf(editor, "stageDecay") == "D");
    CHECK(textOf(editor, "stageSustain") == "S");
    CHECK(textOf(editor, "stageRelease") == "R");
}

TEST_CASE("loading_a_sample_sets_the_sample_path")
{
    EditorFixture fixture;
    int opened = 0;
    fixture.editor.setSampleSources(inMemoryKick(), choosing("kick.wav", &opened));

    click(fixture.editor, "loadSample");

    CHECK(opened == 1);
    CHECK(edited(fixture.document).sampler().samplePath == "kick.wav");
    CHECK(textOf(fixture.editor, "sampleFile") == "kick.wav");
}

TEST_CASE("cancelled_chooser_keeps_the_sample_path")
{
    EditorFixture fixture;
    setSamplePath(fixture.document, "kick.wav");
    int opened = 0;
    fixture.editor.setSampleSources(inMemoryKick(), choosing({}, &opened));

    click(fixture.editor, "loadSample");

    CHECK(opened == 1);
    CHECK(edited(fixture.document).sampler().samplePath == "kick.wav");
}

TEST_CASE("file_chosen_after_the_editor_is_gone_is_dropped")
{
    beatrix::ProjectDocument document;
    beatrix::test::FakeTransport transport;
    std::function<void(const juce::String&)> pending;
    {
        beatrix::InstrumentEditor gone(document, editedChannel, transport);
        gone.setSampleSources(inMemoryKick(), keeping(pending));
        click(gone, "loadSample");
    }

    REQUIRE(pending != nullptr);
    pending("kick.wav"); // the dialog closes after its editor

    CHECK(edited(document).sampler().samplePath.isEmpty());
}

TEST_CASE("sampler_shows_file_name_and_info")
{
    EditorFixture fixture;
    auto& editor = fixture.editor;

    setSamplePath(fixture.document, "kick.wav");

    CHECK(textOf(editor, "sampleFile") == "kick.wav");
    CHECK(find<juce::Label>(editor, "sampleFile").getTooltip() == "kick.wav");
    CHECK(textOf(editor, "sampleInfo") ==
          juce::String(juce::CharPointer_UTF8("44.1 kHz \xc2\xb7 mono \xc2\xb7 0.42 s")));
    CHECK(textOf(editor, "rulerStart") == "0 ms");
    CHECK(textOf(editor, "rulerEnd") == "420 ms");
}

TEST_CASE("sampler_without_a_sample_shows_none")
{
    EditorFixture fixture;
    auto& editor = fixture.editor;

    CHECK(textOf(editor, "sampleFile") == "No sample");
    CHECK(textOf(editor, "sampleInfo").isEmpty());
    CHECK(textOf(editor, "rulerEnd").isEmpty());
    CHECK(accentPixels(find<juce::Component>(editor, "sampleWaveform")) == 0);
}

TEST_CASE("sampler_draws_the_peaks_of_the_file")
{
    EditorFixture fixture;
    auto& waveform = find<juce::Component>(fixture.editor, "sampleWaveform");

    setSamplePath(fixture.document, "kick.wav");

    // A loud first half and a silent second half: only the left half has bars.
    const auto image = snapshotOf(waveform);
    const auto halfWidth = waveform.getWidth() / 2;
    const auto left = image.getClippedImage({0, 0, halfWidth - 10, image.getHeight()});
    const auto right = image.getClippedImage({halfWidth + 10, 0, halfWidth - 10, image.getHeight()});
    CHECK(pixelsOfColour(left, beatrix::colours::accent) > 0);
    CHECK(pixelsOfColour(right, beatrix::colours::accent) == 0);
    CHECK(image.getPixelAt(halfWidth, 4) == beatrix::colours::graphite);
}

TEST_CASE("new_sample_sources_read_the_shown_file_again")
{
    beatrix::ProjectDocument document;
    setSamplePath(document, "kick.wav");
    beatrix::test::FakeTransport transport;
    beatrix::InstrumentEditor editor(document, editedChannel, transport);
    REQUIRE(textOf(editor, "sampleInfo").isEmpty()); // the default opener reads no relative path

    editor.setSampleSources(inMemoryKick(), choosing({}));

    CHECK(textOf(editor, "sampleInfo").startsWith("44.1 kHz"));
}

TEST_CASE("unrelated_changes_do_not_read_the_file_again")
{
    EditorFixture fixture;
    int opens = 0;
    fixture.editor.setSampleSources(inMemoryKick(&opens), choosing({}));
    setSamplePath(fixture.document, "kick.wav");
    REQUIRE(opens == 1);

    setSamplerGain(fixture.document, -6.0F);

    CHECK(opens == 1);
}

TEST_CASE("sampler_reads_a_real_file_by_default")
{
    beatrix::ProjectDocument document;
    setSamplePath(document, juce::File(BEATRIX_KIT_DIR).getChildFile("kick.wav").getFullPathName());
    beatrix::test::FakeTransport transport;

    beatrix::InstrumentEditor editor(document, editedChannel, transport);

    CHECK(textOf(editor, "sampleFile") == "kick.wav");
    CHECK(textOf(editor, "sampleInfo").contains("kHz"));
}

TEST_CASE("relative_path_is_not_read_from_the_working_directory")
{
    const WorkingDirectory kit(juce::File(BEATRIX_KIT_DIR));
    beatrix::ProjectDocument document;
    setSamplePath(document, "kick.wav");
    beatrix::test::FakeTransport transport;

    beatrix::InstrumentEditor editor(document, editedChannel, transport);

    CHECK(textOf(editor, "sampleFile") == "kick.wav");
    CHECK(textOf(editor, "sampleInfo").isEmpty());
}

TEST_CASE("changing_gain_updates_the_model")
{
    EditorFixture fixture;
    auto& editor = fixture.editor;
    checkSlider(editor, "samplerGain", beatrix::minGainDb, beatrix::maxGainDb, 0.0, -27.0);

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

    const auto& synth = edited(fixture.document).synth();
    CHECK(synth.attackMs == 20.0F);
    CHECK(synth.decayMs == 300.0F);
    CHECK(synth.sustain == 0.5F);
    CHECK(synth.releaseMs == 400.0F);
    CHECK(synth.cutoffHz == 2400.0F);
    CHECK(synth.resonance == 0.35F);
    CHECK(synth.gainDb == -2.0F);
}

TEST_CASE("synth_values_are_written_in_their_units")
{
    EditorFixture fixture;
    makeSynth(fixture.document);
    auto& editor = fixture.editor;

    drag(editor, "attack", 20.0);
    drag(editor, "sustain", 0.5);
    drag(editor, "cutoff", 2400.0);
    drag(editor, "resonance", 0.35);
    drag(editor, "synthGain", -2.0);

    CHECK(textOf(editor, "attackValue") == "20 ms");
    CHECK(textOf(editor, "sustainValue") == "50 %");
    CHECK(textOf(editor, "cutoffValue") == "2.4 kHz");
    CHECK(textOf(editor, "resonanceValue") == "0.35");
    CHECK(textOf(editor, "synthGainValue") == "-2.0 dB");
}

TEST_CASE("waveform_buttons_choose_the_waveform")
{
    EditorFixture fixture;
    makeSynth(fixture.document);
    auto& editor = fixture.editor;

    click(editor, "waveformSquare");
    CHECK(edited(fixture.document).synth().waveform == Waveform::square);
    CHECK(find<juce::Button>(editor, "waveformSquare").getToggleState());
    CHECK_FALSE(find<juce::Button>(editor, "waveformSaw").getToggleState());

    click(editor, "waveformSine");
    CHECK(edited(fixture.document).synth().waveform == Waveform::sine);
    CHECK(find<juce::Button>(editor, "waveformSine").getToggleState());

    click(editor, "waveformTriangle");
    CHECK(edited(fixture.document).synth().waveform == Waveform::triangle);

    click(editor, "waveformSaw");
    CHECK(edited(fixture.document).synth().waveform == Waveform::saw);
}

TEST_CASE("waveform_buttons_are_named_after_their_waveform")
{
    EditorFixture fixture;
    auto& editor = fixture.editor;

    CHECK(find<juce::Button>(editor, "waveformSine").getButtonText() == "Sine");
    CHECK(find<juce::Button>(editor, "waveformSaw").getButtonText() == "Saw");
    CHECK(find<juce::Button>(editor, "waveformSquare").getButtonText() == "Square");
    CHECK(find<juce::Button>(editor, "waveformTriangle").getButtonText() == "Triangle");
}

TEST_CASE("synth_controls_cover_the_parameter_ranges")
{
    EditorFixture fixture;
    auto& editor = fixture.editor;
    const beatrix::SynthParams defaults;

    checkSlider(editor, "attack", 0.0, 2000.0, defaults.attackMs, 250.0);
    checkSlider(editor, "decay", 0.0, 5000.0, defaults.decayMs, 500.0);
    checkSlider(editor, "sustain", 0.0, 1.0, defaults.sustain, 0.5);
    checkSlider(editor, "release", 0.0, 5000.0, defaults.releaseMs, 500.0);
    // The cutoff is logarithmic: 632 Hz, the geometric middle of 20 Hz and 20 kHz, sits half way along the slider.
    checkSlider(editor, "cutoff", 20.0, 20000.0, defaults.cutoffHz, 632.455532);
    checkSlider(editor, "resonance", 0.0, 1.0, defaults.resonance, 0.5);
    checkSlider(editor, "synthGain", beatrix::minGainDb, beatrix::maxGainDb, defaults.gainDb, -27.0);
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

    rename(fixture.document, "Rim");
    setSamplerGain(fixture.document, -12.0F);

    // Showing the change writes nothing back.
    CHECK(counter.changes == 2);
    CHECK(textOf(editor, "channelName") == "Rim");
    CHECK(find<juce::Slider>(editor, "samplerGain").getValue() == -12.0);
    CHECK(textOf(editor, "samplerGainValue") == "-12.0 dB");
    fixture.document.removeListener(&counter);
}

TEST_CASE("synth_controls_follow_model_changes")
{
    EditorFixture fixture;
    auto& editor = fixture.editor;

    setSynth(fixture.document, changedSynth());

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
}

TEST_CASE("synth_views_follow_model_changes")
{
    EditorFixture fixture;
    auto& envelope = find<beatrix::EnvelopeView>(fixture.editor, "envelopeView");
    makeSynth(fixture.document);
    checkStageNames(envelope, beatrix::SynthParams{});

    setSynth(fixture.document, changedSynth());

    CHECK(textOf(fixture.editor, "waveformViewCaption") ==
          juce::String(juce::CharPointer_UTF8("WAVEFORM \xc2\xb7 TRIANGLE")));
    checkStageNames(envelope, changedSynth());
}

TEST_CASE("views_repaint_when_their_shape_changes")
{
    EditorFixture fixture;
    int sample = 0;
    int waveform = 0;
    int envelope = 0;
    countRepaints(find<juce::Component>(fixture.editor, "sampleWaveform"), sample);
    countRepaints(find<juce::Component>(fixture.editor, "waveformView"), waveform);
    countRepaints(find<juce::Component>(fixture.editor, "envelopeView"), envelope);

    setSamplePath(fixture.document, "kick.wav");
    setSynth(fixture.document, changedSynth());

    CHECK(sample > 0);
    CHECK(waveform > 0);
    CHECK(envelope > 0);
}

TEST_CASE("editor_ignores_a_channel_the_project_no_longer_has")
{
    beatrix::ProjectDocument document;
    beatrix::test::FakeTransport transport;
    beatrix::InstrumentEditor editor(document, 7, transport);
    const auto shownName = textOf(editor, "channelName");

    removeLastChannel(document);
    rename(document, "Kick");

    CHECK(textOf(editor, "channelName") == shownName);
}

TEST_CASE("controls_of_a_removed_channel_change_nothing")
{
    beatrix::ProjectDocument document;
    beatrix::test::FakeTransport transport;
    beatrix::InstrumentEditor editor(document, 7, transport);
    editor.setSampleSources(inMemoryKick(), choosing("kick.wav"));
    removeLastChannel(document);
    const auto before = document.project();

    click(editor, "typeSynth");
    drag(editor, "samplerGain", -3.0);
    click(editor, "loadSample");
    drag(editor, "attack", 20.0);
    click(editor, "noteUp");

    CHECK(document.project() == before);
}

TEST_CASE("editor_lays_out_every_control_inside_without_overlap")
{
    EditorFixture fixture;
    checkLayout(fixture.editor);

    makeSynth(fixture.document);
    checkLayout(fixture.editor);
}

TEST_CASE("editor_header_has_the_mockup_layout")
{
    EditorFixture fixture;
    auto& editor = fixture.editor;

    CHECK(boundsOf(editor, "channelName") == juce::Rectangle<int>(20, 0, 130, 56));
    CHECK(boundsOf(editor, "typeSampler") == juce::Rectangle<int>(150, 14, 86, 28));
    CHECK(boundsOf(editor, "typeSynth") == juce::Rectangle<int>(240, 14, 72, 28));
    CHECK(boundsOf(editor, "subtitle") == juce::Rectangle<int>(332, 0, 568, 56));
    CHECK(boundsOf(editor, "samplerEditor") == juce::Rectangle<int>(0, 57, 920, 443));
}

TEST_CASE("sampler_has_the_mockup_layout")
{
    EditorFixture fixture;
    auto& sampler = find<juce::Component>(fixture.editor, "samplerEditor");

    CHECK(boundsOf(sampler, "sampleFile") == juce::Rectangle<int>(34, 20, 376, 36));
    CHECK(boundsOf(sampler, "sampleInfo") == juce::Rectangle<int>(410, 20, 240, 36));
    CHECK(boundsOf(sampler, "loadSample") == juce::Rectangle<int>(676, 20, 116, 36));
    CHECK(boundsOf(sampler, "samplerPreview") == juce::Rectangle<int>(804, 20, 96, 36));
    CHECK(boundsOf(sampler, "sampleWaveform") == juce::Rectangle<int>(20, 68, 880, 200));
    CHECK(boundsOf(sampler, "rulerStart") == juce::Rectangle<int>(20, 268, 120, 24));
    CHECK(boundsOf(sampler, "rulerEnd") == juce::Rectangle<int>(780, 268, 120, 24));
    CHECK(boundsOf(sampler, "samplerGainCard") == juce::Rectangle<int>(20, 304, 430, 96));
}

TEST_CASE("synth_top_row_has_the_mockup_layout")
{
    EditorFixture fixture;
    makeSynth(fixture.document);
    auto& synth = find<juce::Component>(fixture.editor, "synthEditor");

    CHECK(boundsOf(synth, "waveformSine") == juce::Rectangle<int>(20, 20, 96, 40));
    CHECK(boundsOf(synth, "waveformSaw") == juce::Rectangle<int>(120, 20, 96, 40));
    CHECK(boundsOf(synth, "waveformSquare") == juce::Rectangle<int>(220, 20, 96, 40));
    CHECK(boundsOf(synth, "waveformTriangle") == juce::Rectangle<int>(320, 20, 96, 40));
    CHECK(boundsOf(synth, "noteCaption") == juce::Rectangle<int>(608, 20, 48, 40));
    CHECK(boundsOf(synth, "noteDown") == juce::Rectangle<int>(660, 20, 34, 40));
    CHECK(boundsOf(synth, "note") == juce::Rectangle<int>(694, 20, 56, 40));
    CHECK(boundsOf(synth, "noteUp") == juce::Rectangle<int>(750, 20, 34, 40));
    CHECK(boundsOf(synth, "synthPreview") == juce::Rectangle<int>(804, 20, 96, 40));
}

TEST_CASE("synth_views_and_cards_have_the_mockup_layout")
{
    EditorFixture fixture;
    makeSynth(fixture.document);
    auto& synth = find<juce::Component>(fixture.editor, "synthEditor");

    CHECK(boundsOf(synth, "waveformView") == juce::Rectangle<int>(20, 80, 430, 160));
    CHECK(boundsOf(synth, "envelopeView") == juce::Rectangle<int>(470, 80, 430, 160));
    CHECK(boundsOf(synth, "envelopeCaption") == juce::Rectangle<int>(20, 254, 880, 18));
    CHECK(boundsOf(synth, "filterCaption") == juce::Rectangle<int>(20, 388, 880, 18));
    checkCard(synth, "attack", {20, 278, 205, 96});
    checkCard(synth, "decay", {245, 278, 205, 96});
    checkCard(synth, "sustain", {470, 278, 205, 96});
    checkCard(synth, "release", {695, 278, 205, 96});
    checkCard(synth, "cutoff", {20, 412, 280, 96});
    checkCard(synth, "resonance", {320, 412, 280, 96});
    checkCard(synth, "synthGain", {620, 412, 280, 96});
}

TEST_CASE("synth_views_leave_room_for_their_captions")
{
    EditorFixture fixture;
    makeSynth(fixture.document);
    auto& waveform = find<beatrix::SynthWaveformView>(fixture.editor, "waveformView");
    auto& envelope = find<beatrix::EnvelopeView>(fixture.editor, "envelopeView");

    CHECK(boundsOf(waveform, "waveformViewCaption") == juce::Rectangle<int>(12, 12, 406, 18));
    CHECK(waveform.shapeArea() == juce::Rectangle<float>(12.0F, 30.0F, 406.0F, 118.0F));
    CHECK(boundsOf(envelope, "envelopeViewCaption") == juce::Rectangle<int>(12, 12, 406, 18));
    CHECK(envelope.shapeArea() == juce::Rectangle<float>(12.0F, 30.0F, 406.0F, 104.0F));
}

TEST_CASE("editor_paints_its_background_and_header_line")
{
    EditorFixture fixture;
    auto& editor = fixture.editor;

    const auto image = snapshotOf(editor);

    CHECK(image.getPixelAt(editor.getWidth() / 2, 4) == beatrix::colours::graphite);
    CHECK(image.getPixelAt(editor.getWidth() / 2, beatrix::InstrumentEditor::headerHeight) == beatrix::colours::line);
}

TEST_CASE("sampler_paints_the_file_box")
{
    EditorFixture fixture;
    auto& sampler = find<juce::Component>(fixture.editor, "samplerEditor");

    const auto image = snapshotOf(sampler);

    // Between the left edge of the box (x 20) and the file name (x 34), below its top outline (y 20).
    CHECK(image.getPixelAt(27, 38) == beatrix::colours::graphite);
    CHECK(image.getPixelAt(27, 20) == beatrix::colours::line);
}

TEST_CASE("synth_views_draw_their_shapes")
{
    EditorFixture fixture;
    makeSynth(fixture.document);
    auto& waveform = find<beatrix::SynthWaveformView>(fixture.editor, "waveformView");
    auto& envelope = find<beatrix::EnvelopeView>(fixture.editor, "envelopeView");

    const auto waveformImage = snapshotOf(waveform);
    const auto area = waveform.shapeArea();
    const auto centreY = juce::roundToInt(area.getCentreY());
    // The saw is near the bottom where it starts and near the top where it ends, so the centre line shows at both
    // ends of the shape and stops at its edges.
    CHECK(waveformImage.getPixelAt(juce::roundToInt(area.getX()) + 2, centreY) == beatrix::colours::line);
    CHECK(waveformImage.getPixelAt(juce::roundToInt(area.getRight()) - 3, centreY) == beatrix::colours::line);
    CHECK(waveformImage.getPixelAt(juce::roundToInt(area.getX()) - 2, centreY) == beatrix::colours::graphite);
    CHECK(waveformImage.getPixelAt(waveform.getWidth() / 2, 4) == beatrix::colours::graphite);
    CHECK(accentPixels(waveform) > 0);
    CHECK(accentPixels(envelope) > 0);

    // Below the sustain the shape is filled with a faint accent.
    const auto envelopeImage = snapshotOf(envelope);
    CHECK(envelopeImage.getPixelAt(envelope.getWidth() / 2, 4) == beatrix::colours::graphite);
    const auto filled = envelopeImage.getPixelAt(juce::roundToInt(envelope.shapeArea().getCentreX()),
                                                 juce::roundToInt(envelope.shapeArea().getBottom()) - 3);
    CHECK(filled != beatrix::colours::graphite);
    CHECK(filled.getRed() > beatrix::colours::graphite.getRed());
}
