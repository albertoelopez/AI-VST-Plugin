cmake_minimum_required(VERSION 3.22)

project(AI_VST VERSION 0.1.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
enable_testing()

add_subdirectory(JUCE)

juce_add_plugin(AIVST
    COMPANY_NAME "AI VST"
    BUNDLE_ID "com.aivst.plugin"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT TRUE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    COPY_PLUGIN_AFTER_BUILD TRUE
    PLUGIN_MANUFACTURER_CODE AiVs
    PLUGIN_CODE AiV1
    FORMATS AU VST3 Standalone
    PRODUCT_NAME "AI VST"
)

target_sources(AIVST
    PRIVATE
        Source/PluginProcessor.cpp
        Source/PluginProcessor.h
        Source/PluginEditor.cpp
        Source/PluginEditor.h
        Source/ApiClient.cpp
        Source/ApiClient.h
        Source/GenerationPanel.cpp
        Source/GenerationPanel.h
        Source/StemSeparationPanel.cpp
        Source/StemSeparationPanel.h
        Source/MixAnalysisPanel.cpp
        Source/MixAnalysisPanel.h
        Source/StudioPanel.cpp
        Source/StudioPanel.h
        Source/CustomLookAndFeel.cpp
        Source/CustomLookAndFeel.h
        Source/HistoryManager.cpp
        Source/HistoryManager.h
)

target_compile_definitions(AIVST
    PUBLIC
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=1
        JUCE_VST3_CAN_REPLACE_VST2=0
)

find_package(CURL REQUIRED)

target_link_libraries(AIVST
    PRIVATE
        juce::juce_audio_utils
        juce::juce_dsp
        juce::juce_gui_extra
        CURL::libcurl
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags
)

add_executable(AIVSTTests
    tests/PluginTests.cpp
    Source/HistoryManager.cpp
)

target_include_directories(AIVSTTests PRIVATE Source)

target_link_libraries(AIVSTTests
    PRIVATE
        juce::juce_core
        juce::juce_data_structures
        CURL::libcurl
)

add_test(NAME AIVSTTests COMMAND AIVSTTests)
