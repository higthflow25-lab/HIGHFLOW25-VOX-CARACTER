cmake_minimum_required(VERSION 3.22)

project(HIGHFLOW25_VOX_CARACTER VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(MSVC)
    add_compile_options(/W4 /MP)
else()
    add_compile_options(-Wall -Wextra -Wpedantic)
endif()

include(FetchContent)

FetchContent_Declare(
    JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG        8.0.4
    GIT_SHALLOW    TRUE
)
FetchContent_MakeAvailable(JUCE)

juce_add_plugin(HIGHFLOW25_VOX_CARACTER
    COMPANY_NAME "HIGHFLOW25"
    BUNDLE_ID "com.highflow25.voxcaracter"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    PLUGIN_MANUFACTURER_CODE Hf25
    PLUGIN_CODE VxCr
    FORMATS VST3
    PRODUCT_NAME "HIGHFLOW25 VOX CARACTER"
)

juce_generate_juce_header(HIGHFLOW25_VOX_CARACTER)

target_sources(HIGHFLOW25_VOX_CARACTER
    PRIVATE
        Source/PluginProcessor.cpp
        Source/PluginProcessor.h
        Source/PluginEditor.cpp
        Source/PluginEditor.h
        Source/DSP/BrilloExciter.h
        Source/DSP/ParallelMixer.h
        Source/UI/HighflowLookAndFeel.h
)

target_include_directories(HIGHFLOW25_VOX_CARACTER
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/Source
)

target_compile_definitions(HIGHFLOW25_VOX_CARACTER
    PUBLIC
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0
        JUCE_DISPLAY_SPLASH_SCREEN=0
        JucePlugin_VersionString="0.1.0"
)

target_link_libraries(HIGHFLOW25_VOX_CARACTER
    PRIVATE
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags
)

enable_testing()

add_executable(VoxCaracterNullTest
    Tests/NullTest.cpp
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp
)

target_include_directories(VoxCaracterNullTest
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/Source
)

target_compile_definitions(VoxCaracterNullTest
    PRIVATE
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0
        JUCE_DISPLAY_SPLASH_SCREEN=0
        JucePlugin_Name="HIGHFLOW25 VOX CARACTER"
        JucePlugin_Manufacturer="HIGHFLOW25"
        JucePlugin_VersionString="0.1.0"
        JucePlugin_IsSynth=0
        JucePlugin_WantsMidiInput=0
        JucePlugin_ProducesMidiOutput=0
        JucePlugin_IsMidiEffect=0
        JucePlugin_EditorRequiresKeyboardFocus=0
        JucePlugin_ManufacturerCode=0x48663235
        JucePlugin_PluginCode=0x56784372
)

target_link_libraries(VoxCaracterNullTest
    PRIVATE
        juce::juce_audio_utils
        juce::juce_dsp
)

add_test(NAME NullTest COMMAND VoxCaracterNullTest)