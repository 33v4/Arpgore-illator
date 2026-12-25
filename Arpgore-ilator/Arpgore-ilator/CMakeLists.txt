cmake_minimum_required(VERSION 3.22)
project(Arpgorilator VERSION 1.0.0 LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
# Static MSVC runtime: no redistributable needed on the user's PC
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

include(FetchContent)
FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
                          GIT_TAG 8.0.8 GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(JUCE)

juce_add_plugin(Arpgorilator
    PRODUCT_NAME "Arpgore-ilator"
    COMPANY_NAME "TearedTech"
    PLUGIN_MANUFACTURER_CODE Ttch
    PLUGIN_CODE Argr
    FORMATS VST3
    VST3_CATEGORIES Fx Distortion)

juce_add_binary_data(Assets SOURCES Assets/face.jpg Assets/open.wav
    Assets/RubikGlitch.ttf Assets/Audiowide.ttf)
set_target_properties(Assets PROPERTIES POSITION_INDEPENDENT_CODE ON)

set(DEFS JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)
set(LIBS Assets juce::juce_audio_utils juce::juce_dsp juce::juce_recommended_config_flags)
target_sources(Arpgorilator PRIVATE Source/Processor.cpp Source/Editor.cpp)
target_compile_definitions(Arpgorilator PUBLIC ${DEFS})
target_link_libraries(Arpgorilator PRIVATE ${LIBS})

option(BUILD_TESTS "Offline DSP test" OFF)
if(BUILD_TESTS)
    juce_add_console_app(DspTest)
    target_sources(DspTest PRIVATE Tests/Test.cpp Source/Processor.cpp Source/Editor.cpp)
    target_compile_definitions(DspTest PRIVATE ${DEFS})
    target_link_libraries(DspTest PRIVATE ${LIBS})
endif()
