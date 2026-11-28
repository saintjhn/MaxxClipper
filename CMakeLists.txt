cmake_minimum_required(VERSION 3.22)
project(MaxxClipper VERSION 0.1.1 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include(CTest)
if(BUILD_TESTING AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/tests/dsp/CoreTests.cpp")
    add_executable(MaxxClipperDSPTests tests/dsp/CoreTests.cpp)
    target_include_directories(MaxxClipperDSPTests PRIVATE src/dsp)
    add_test(NAME MaxxClipperDSPTests COMMAND MaxxClipperDSPTests)
endif()

option(MAXXCLIPPER_BUILD_PLUGIN "Build the JUCE plugin" ON)
if(MAXXCLIPPER_BUILD_PLUGIN)
    include(FetchContent)
    # JUCE 8.0.8
    FetchContent_Declare(JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG d6181bde38d858c283c3b7bf699ce6340c050b5d)
    FetchContent_MakeAvailable(JUCE)

    set(plugin_formats VST3)
    if(APPLE)
        list(APPEND plugin_formats AU)
    endif()
    juce_add_plugin(MaxxClipper
        BUNDLE_ID com.maxxclipper.plugin
        PLUGIN_MANUFACTURER_CODE MxCl
        PLUGIN_CODE MxCp
        FORMATS ${plugin_formats}
        PRODUCT_NAME "MaxxClipper")
    target_sources(MaxxClipper PRIVATE
        src/plugin/PluginProcessor.cpp src/ui/PluginEditor.cpp)
    target_include_directories(MaxxClipper PRIVATE src/dsp src/plugin src/ui)
    target_compile_definitions(MaxxClipper PRIVATE
        JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)
    target_link_libraries(MaxxClipper PRIVATE
        juce::juce_audio_processors juce::juce_recommended_config_flags)
endif()
