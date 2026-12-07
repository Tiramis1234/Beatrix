add_library(engine STATIC
    src/EffectChain.cpp
    src/Engine.cpp
    src/EngineBridge.cpp
    src/InstrumentFactory.cpp
    src/MixerTrackProcessor.cpp
    src/PeakMeter.cpp
    src/SampleLoader.cpp
    src/SamplerInstrument.cpp
    src/StepClock.cpp
    src/SynthInstrument.cpp
    src/WavExporter.cpp
    src/WindowTitle.cpp)
add_library(beatrix::engine ALIAS engine)

target_include_directories(engine PUBLIC include)
# beatrix::juce brings juce_audio_basics, juce_audio_formats and juce_dsp, compiled once there.
target_link_libraries(engine PUBLIC beatrix::model beatrix::juce)

beatrix_set_warnings(engine)
beatrix_enable_coverage(engine)
beatrix_enable_mutation(engine)
