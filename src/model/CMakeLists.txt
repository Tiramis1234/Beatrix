add_library(model STATIC
    src/Channel.cpp
    src/DefaultProject.cpp
    src/InstrumentParams.cpp
    src/MixerRules.cpp
    src/MixerTrack.cpp
    src/Pattern.cpp
    src/ProductInfo.cpp
    src/Project.cpp
    src/ProjectDocument.cpp
    src/ProjectFile.cpp)
add_library(beatrix::model ALIAS model)

target_include_directories(model PUBLIC include)
target_compile_definitions(model PRIVATE BEATRIX_VERSION="${PROJECT_VERSION}")
target_link_libraries(model PUBLIC beatrix::juce)

beatrix_set_warnings(model)
beatrix_enable_coverage(model)
beatrix_enable_mutation(model)
