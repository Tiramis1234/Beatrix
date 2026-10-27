juce_add_gui_app(app
    PRODUCT_NAME Beatrix
    COMPANY_NAME Beatrix)

target_sources(app PRIVATE Main.cpp)
target_link_libraries(app PRIVATE beatrix::engine beatrix::model)

beatrix_set_warnings(app)
