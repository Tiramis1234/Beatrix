include(Catch)

add_executable(beatrix_tests
    unit/ProductInfoTests.cpp
    unit/WindowTitleTests.cpp)

target_link_libraries(beatrix_tests PRIVATE beatrix::engine beatrix::model Catch2::Catch2WithMain)

beatrix_set_warnings(beatrix_tests)

catch_discover_tests(beatrix_tests)
