# Space Grotesk and JetBrains Mono are embedded so the GUI does not depend on installed fonts;
# their OFL licences live next to them in assets/fonts (ADR-0013).
juce_add_binary_data(beatrix_binary_data
    HEADER_NAME BinaryData.h
    NAMESPACE BeatrixBinaryData
    SOURCES
        ../../assets/fonts/SpaceGrotesk-Regular.ttf
        ../../assets/fonts/SpaceGrotesk-Bold.ttf
        ../../assets/fonts/JetBrainsMono-Regular.ttf
        ../../assets/fonts/JetBrainsMono-Bold.ttf)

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
