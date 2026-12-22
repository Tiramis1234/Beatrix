include(Catch)

add_executable(beatrix_tests
    unit/ChannelTests.cpp
    unit/DefaultProjectTests.cpp
    unit/EffectChainTests.cpp
    unit/EngineBridgeTests.cpp
    unit/EngineMixTests.cpp
    unit/EnginePeakTests.cpp
    unit/EnginePreviewTests.cpp
    unit/EngineRenderTests.cpp
    unit/InstrumentFactoryTests.cpp
    unit/InstrumentParamsTests.cpp
    unit/MixerRulesTests.cpp
    unit/MixerTrackProcessorTests.cpp
    unit/MixerTrackTests.cpp
    unit/PatternTests.cpp
    unit/PeakMeterTests.cpp
    unit/ProductInfoTests.cpp
    regression/ProjectFormatV1Tests.cpp
    unit/ProjectDocumentTests.cpp
    unit/ProjectDocumentUndoTests.cpp
    unit/ProjectFileLoadTests.cpp
    unit/ProjectFileSaveTests.cpp
    unit/ProjectTests.cpp
    unit/RealtimeSnapshotTests.cpp
    unit/SampleLoaderTests.cpp
    unit/SamplerInstrumentTests.cpp
    unit/StepClockTests.cpp
    unit/SynthEnvelopeTests.cpp
    unit/SynthFilterTests.cpp
    unit/SynthInstrumentTests.cpp
    unit/WavExporterTests.cpp
    unit/WindowTitleTests.cpp)

target_link_libraries(beatrix_tests PRIVATE beatrix::engine beatrix::model Catch2::Catch2WithMain)
# The default project tests check that the shipped kit files exist.
target_compile_definitions(beatrix_tests PRIVATE BEATRIX_KIT_DIR="${PROJECT_SOURCE_DIR}/assets/samples"
    BEATRIX_FIXTURES_DIR="${CMAKE_CURRENT_SOURCE_DIR}/regression/fixtures")

beatrix_set_warnings(beatrix_tests)
# The linker may keep the tests' copy of an inline model function, so it has to be instrumented too.
beatrix_enable_coverage(beatrix_tests)

catch_discover_tests(beatrix_tests)

add_executable(beatrix_gui_tests
    gui/AudioHostTests.cpp
    gui/AudioSettingsTests.cpp
    gui/ChannelEditTests.cpp
    gui/ChannelRackChannelsTests.cpp
    gui/ChannelRackDropTests.cpp
    gui/ChannelRackScrollTests.cpp
    gui/ChannelRackStepCountTests.cpp
    gui/ChannelRackTests.cpp
    gui/EditorTextTests.cpp
    gui/ExportWavTests.cpp
    gui/GuiTestMain.cpp
    gui/InstrumentEditorTests.cpp
    gui/LevelMeterTests.cpp
    gui/LevelMonitorTests.cpp
    gui/LogoTests.cpp
    gui/MainComponentLayoutTests.cpp
    gui/MenuBarTests.cpp
    gui/ParameterCardTests.cpp
    gui/MixerViewTests.cpp
    gui/OpenProjectTests.cpp
    gui/RenameChannelTests.cpp
    gui/SampleOverviewTests.cpp
    gui/SampleManagerTests.cpp
    gui/SamplerEditorTests.cpp
    gui/SaveProjectTests.cpp
    gui/TransportBarTempoTests.cpp
    gui/TransportBarTests.cpp
    gui/UnsavedChangesTests.cpp
    gui/WindowStateTests.cpp
    regression/FaderTextRegressionTests.cpp)

target_link_libraries(beatrix_gui_tests PRIVATE beatrix::gui Catch2::Catch2)
# The main component test plays the shipped kit.
target_compile_definitions(beatrix_gui_tests PRIVATE BEATRIX_KIT_DIR="${PROJECT_SOURCE_DIR}/assets/samples")
# The test main creates the window manager atoms that JUCE windows need under a bare Xvfb.
if(UNIX AND NOT APPLE)
    find_package(X11 REQUIRED)
    target_link_libraries(beatrix_gui_tests PRIVATE X11::X11)
endif()

beatrix_set_warnings(beatrix_gui_tests)

# PRE_TEST lists the tests when CTest runs, not at build time, because listing starts the JUCE GUI,
# which needs a display (xvfb-run on headless Linux).
catch_discover_tests(beatrix_gui_tests DISCOVERY_MODE PRE_TEST)

# The golden render (#48): the test compares a render with tests/e2e/golden/, the tool writes those files.
add_library(beatrix_golden STATIC e2e/GoldenRender.cpp)
target_link_libraries(beatrix_golden PUBLIC beatrix::engine)
beatrix_set_warnings(beatrix_golden)

add_executable(beatrix_e2e_tests
    e2e/GoldenRenderTests.cpp
    e2e/PlaybackRenderTests.cpp)

target_link_libraries(beatrix_e2e_tests PRIVATE beatrix_golden beatrix::engine Catch2::Catch2WithMain)
target_compile_definitions(beatrix_e2e_tests PRIVATE BEATRIX_E2E_DIR="${CMAKE_CURRENT_SOURCE_DIR}/e2e")

beatrix_set_warnings(beatrix_e2e_tests)
beatrix_enable_coverage(beatrix_e2e_tests)

catch_discover_tests(beatrix_e2e_tests PROPERTIES LABELS e2e)

# Writes the golden WAV from a project; run it through scripts/render-golden.sh, never from a test.
add_executable(beatrix_render_golden e2e/RenderGolden.cpp)
target_link_libraries(beatrix_render_golden PRIVATE beatrix_golden)
beatrix_set_warnings(beatrix_render_golden)

# Replaces the global operator new to count allocations on the audio thread (#120), so it is its own executable and
# the other test binaries keep the standard allocator.
add_executable(beatrix_realtime_tests
    realtime/RealtimeGuard.cpp
    realtime/RealtimeTestMain.cpp
    realtime/RealtimeTests.cpp)

target_link_libraries(beatrix_realtime_tests PRIVATE beatrix::gui beatrix::engine Catch2::Catch2)

beatrix_set_warnings(beatrix_realtime_tests)

# PRE_TEST for the same reason as the GUI tests: listing the tests starts JUCE.
catch_discover_tests(beatrix_realtime_tests DISCOVERY_MODE PRE_TEST PROPERTIES LABELS realtime)
