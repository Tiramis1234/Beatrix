# JUCE modules are interface targets that compile their sources into every target linking them.
# Building them once into a single static library keeps model, engine, app and tests free of
# duplicate JUCE symbols and guarantees one set of module options across the whole project.
add_library(beatrix_juce STATIC)
add_library(beatrix::juce ALIAS beatrix_juce)

target_link_libraries(beatrix_juce
    PRIVATE
        juce::juce_core
        juce::juce_audio_basics
        juce::juce_audio_formats
        juce::juce_audio_devices
        juce::juce_audio_utils
        juce::juce_dsp
        juce::juce_gui_basics
    PUBLIC
        juce::juce_recommended_config_flags)

target_compile_definitions(beatrix_juce
    PUBLIC
        JUCE_STANDALONE_APPLICATION=1
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_ASIO=$<BOOL:${BEATRIX_WITH_ASIO}>
        JUCE_WASAPI=1
    INTERFACE
        $<TARGET_PROPERTY:beatrix_juce,COMPILE_DEFINITIONS>)

target_include_directories(beatrix_juce SYSTEM INTERFACE "${juce_SOURCE_DIR}/modules")

set_target_properties(beatrix_juce PROPERTIES
    POSITION_INDEPENDENT_CODE TRUE
    VISIBILITY_INLINES_HIDDEN TRUE
    C_VISIBILITY_PRESET hidden
    CXX_VISIBILITY_PRESET hidden)
