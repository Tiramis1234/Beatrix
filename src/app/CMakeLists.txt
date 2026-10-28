# Space Grotesk and JetBrains Mono are embedded so the GUI does not depend on installed fonts;
# their OFL licences live next to them in assets/fonts (ADR-0013). The file names avoid separators
# because juceaide turns "Name.ttf" into the identifier "Name_ttf".
set(beatrix_font_files
    ${CMAKE_CURRENT_SOURCE_DIR}/../../assets/fonts/SpaceGroteskRegular.ttf
    ${CMAKE_CURRENT_SOURCE_DIR}/../../assets/fonts/SpaceGroteskBold.ttf
    ${CMAKE_CURRENT_SOURCE_DIR}/../../assets/fonts/JetBrainsMonoRegular.ttf
    ${CMAKE_CURRENT_SOURCE_DIR}/../../assets/fonts/JetBrainsMonoBold.ttf)

juce_add_binary_data(beatrix_binary_data
    HEADER_NAME BinaryData.h
    NAMESPACE BeatrixBinaryData
    SOURCES ${beatrix_font_files})

# juceaide writes BinaryData.h only while building, but clang-tidy (the format-lint job) runs on a
# configured tree that was never built. Write the declarations it needs during configure; a build
# replaces the file with juceaide's own copy.
set(beatrix_binary_data_header
    "${CMAKE_CURRENT_BINARY_DIR}/juce_binarydata_beatrix_binary_data/JuceLibraryCode/BinaryData.h")
set(beatrix_binary_data_declarations
    "// Written by CMake before the first build; see the comment in src/app/CMakeLists.txt.\n\n#pragma once\n\nnamespace BeatrixBinaryData\n{\n")
foreach(font IN LISTS beatrix_font_files)
    get_filename_component(font_file "${font}" NAME)
    string(REGEX REPLACE "[^A-Za-z0-9]" "_" font_symbol "${font_file}")
    file(SIZE "${font}" font_size)
    string(APPEND beatrix_binary_data_declarations
        "    extern const char* ${font_symbol};\n    const int ${font_symbol}Size = ${font_size};\n\n")
endforeach()
string(APPEND beatrix_binary_data_declarations "} // namespace BeatrixBinaryData\n")
file(WRITE "${beatrix_binary_data_header}" "${beatrix_binary_data_declarations}")

add_library(gui STATIC
    src/BeatrixLookAndFeel.cpp
    src/ChannelRack.cpp
    src/MainComponent.cpp
    src/MixerView.cpp
    src/TransportBar.cpp)
add_library(beatrix::gui ALIAS gui)
set_target_properties(gui PROPERTIES OUTPUT_NAME beatrix_gui)

target_include_directories(gui PUBLIC include)
target_link_libraries(gui PUBLIC beatrix::engine beatrix::model PRIVATE beatrix_binary_data)

beatrix_set_warnings(gui)

juce_add_gui_app(app
    PRODUCT_NAME Beatrix
    COMPANY_NAME Beatrix)

target_sources(app PRIVATE Main.cpp)
target_link_libraries(app PRIVATE beatrix::gui)

beatrix_set_warnings(app)
