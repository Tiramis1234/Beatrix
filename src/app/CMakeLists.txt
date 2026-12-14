# Space Grotesk and JetBrains Mono are embedded so the GUI does not depend on installed fonts;
# their OFL licences live next to them in assets/fonts (ADR-0013). The file names avoid separators
# because juceaide turns "Name.ttf" into the identifier "Name_ttf".
set(beatrix_font_files
    ${CMAKE_CURRENT_SOURCE_DIR}/../../assets/fonts/SpaceGroteskRegular.ttf
    ${CMAKE_CURRENT_SOURCE_DIR}/../../assets/fonts/SpaceGroteskBold.ttf
    ${CMAKE_CURRENT_SOURCE_DIR}/../../assets/fonts/JetBrainsMonoRegular.ttf
    ${CMAKE_CURRENT_SOURCE_DIR}/../../assets/fonts/JetBrainsMonoBold.ttf)

# The logo mark of docs/ui, drawn in the transport bar and used as the window and app icon (ADR-0055).
set(beatrix_logo_file ${CMAKE_CURRENT_SOURCE_DIR}/../../assets/images/LogoMark.png)

juce_add_binary_data(beatrix_binary_data
    HEADER_NAME BinaryData.h
    NAMESPACE BeatrixBinaryData
    SOURCES ${beatrix_font_files} ${beatrix_logo_file})

add_library(gui STATIC
    src/AudioHost.cpp
    src/AppCommands.cpp
    src/AudioSettings.cpp
    src/BeatrixLookAndFeel.cpp
    src/ChannelEdit.cpp
    src/ChannelRack.cpp
    src/EditorText.cpp
    src/EngineTransport.cpp
    src/ExportWavPanel.cpp
    src/InstrumentEditor.cpp
    src/LevelMeter.cpp
    src/LevelMonitor.cpp
    src/Logo.cpp
    src/MainComponent.cpp
    src/MixerStrip.cpp
    src/MixerView.cpp
    src/ParameterCard.cpp
    src/SampleManager.cpp
    src/SamplerEditor.cpp
    src/SampleOverview.cpp
    src/StepCell.cpp
    src/SynthEditor.cpp
    src/TransportBar.cpp
    src/UnsavedChanges.cpp
    src/WavExportJob.cpp
    src/WindowState.cpp)
add_library(beatrix::gui ALIAS gui)
set_target_properties(gui PROPERTIES OUTPUT_NAME beatrix_gui)

target_include_directories(gui PUBLIC include)
target_link_libraries(gui PUBLIC beatrix::engine beatrix::model PRIVATE beatrix_binary_data)

beatrix_set_warnings(gui)
beatrix_enable_mutation(gui)

juce_add_gui_app(app
    PRODUCT_NAME Beatrix
    COMPANY_NAME Beatrix
    ICON_BIG ${beatrix_logo_file}
    ICON_SMALL ${beatrix_logo_file})

target_sources(app PRIVATE Main.cpp)
target_link_libraries(app PRIVATE beatrix::gui)

beatrix_set_warnings(app)

# The CC0 drum kit of the default project (ADR-0031) is copied next to the binary, where the app looks for it.
add_custom_command(TARGET app POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        ${CMAKE_CURRENT_SOURCE_DIR}/../../assets/samples $<TARGET_FILE_DIR:app>/samples
    VERBATIM)
