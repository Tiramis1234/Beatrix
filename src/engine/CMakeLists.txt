add_library(engine STATIC
    src/Engine.cpp
    src/EngineBridge.cpp
    src/InstrumentFactory.cpp
    src/MixerTrackProcessor.cpp
    src/SampleLoader.cpp
    src/SamplerInstrument.cpp
    src/StepClock.cpp
    src/WindowTitle.cpp)
add_library(beatrix::engine ALIAS engine)

target_include_directories(engine PUBLIC include)
target_link_libraries(engine PUBLIC beatrix::model)

beatrix_set_warnings(engine)
beatrix_enable_coverage(engine)
beatrix_enable_mutation(engine)
