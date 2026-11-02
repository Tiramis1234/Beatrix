cmake_minimum_required(VERSION 3.25)

project(Beatrix VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

option(BEATRIX_WITH_ASIO "Enable the ASIO audio driver on Windows" OFF)
option(BEATRIX_COVERAGE "Instrument model, engine and beatrix_tests for coverage" OFF)
option(BEATRIX_MUTATION "Instrument model, engine and the GUI library for Mull mutation testing (Clang)" OFF)
set(BEATRIX_MULL_PLUGIN "/usr/lib/mull-ir-frontend-18" CACHE FILEPATH "Mull IR frontend plugin used when BEATRIX_MUTATION is ON")
if(BEATRIX_MUTATION AND NOT EXISTS "${BEATRIX_MULL_PLUGIN}")
    message(FATAL_ERROR "BEATRIX_MUTATION needs Mull; ${BEATRIX_MULL_PLUGIN} not found (set BEATRIX_MULL_PLUGIN)")
endif()
option(BEATRIX_WARNINGS_AS_ERRORS "Treat compiler warnings as errors" OFF)
option(BEATRIX_BUILD_TESTS "Build the test suite" ON)

list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cmake")
include(Dependencies)
include(Warnings)
include(JuceModules)

add_subdirectory(src/model)
add_subdirectory(src/engine)
add_subdirectory(src/app)

if(BEATRIX_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()
