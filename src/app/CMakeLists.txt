add_library(gui STATIC
    src/ChannelRack.cpp
    src/MainComponent.cpp
    src/MixerView.cpp
    src/TransportBar.cpp)
add_library(beatrix::gui ALIAS gui)
set_target_properties(gui PROPERTIES OUTPUT_NAME beatrix_gui)

target_include_directories(gui PUBLIC include)
target_link_libraries(gui PUBLIC beatrix::engine beatrix::model)

beatrix_set_warnings(gui)

juce_add_gui_app(app
    PRODUCT_NAME Beatrix
    COMPANY_NAME Beatrix)

target_sources(app PRIVATE Main.cpp)
target_link_libraries(app PRIVATE beatrix::gui)

beatrix_set_warnings(app)
