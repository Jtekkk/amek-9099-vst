cmake_minimum_required(VERSION 3.22)

project(Amek9099 VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

include(FetchContent)
FetchContent_Declare(
    JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG        8.0.13
    GIT_SHALLOW    TRUE
)
FetchContent_MakeAvailable(JUCE)

set(AMEK_FORMATS VST3 Standalone)
if(APPLE)
    list(APPEND AMEK_FORMATS AU)
endif()

juce_add_plugin(Amek9099
    PRODUCT_NAME              "Tekk Engineering AMEK 9099"
    COMPANY_NAME              "Tekk Engineering Audio Labs"
    BUNDLE_ID                 com.teal.amek9099
    PLUGIN_MANUFACTURER_CODE  Teal
    PLUGIN_CODE               Am99
    FORMATS                   ${AMEK_FORMATS}
    IS_SYNTH                  FALSE
    NEEDS_MIDI_INPUT          FALSE
    NEEDS_MIDI_OUTPUT         FALSE
    IS_MIDI_EFFECT            FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD   FALSE
    VST3_CATEGORIES           Fx EQ Dynamics
    AU_MAIN_TYPE              kAudioUnitType_Effect
)

target_sources(Amek9099 PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp
)

target_include_directories(Amek9099 PRIVATE Source)

target_compile_definitions(Amek9099 PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
)

target_link_libraries(Amek9099
    PRIVATE
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_warning_flags
)

# -- Headless DSP smoke tests (run in CI on every platform) -------------------
juce_add_console_app(Amek9099Tests PRODUCT_NAME "Amek9099Tests")

target_sources(Amek9099Tests PRIVATE
    Tests/SmokeTest.cpp
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp
)

target_include_directories(Amek9099Tests PRIVATE Source)

target_compile_definitions(Amek9099Tests PRIVATE
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_MODAL_LOOPS_PERMITTED=1
)

target_link_libraries(Amek9099Tests
    PRIVATE
        juce::juce_audio_utils
        juce::juce_dsp
        juce::juce_recommended_config_flags
)

# -- Offline characterisation harness (writes CSV + SVG plots) ----------------
juce_add_console_app(Amek9099Measure PRODUCT_NAME "Amek9099Measure")

target_sources(Amek9099Measure PRIVATE
    Tools/Measure.cpp
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp
)

target_include_directories(Amek9099Measure PRIVATE Source)

target_compile_definitions(Amek9099Measure PRIVATE
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
)

target_link_libraries(Amek9099Measure
    PRIVATE
        juce::juce_audio_utils
        juce::juce_dsp
        juce::juce_recommended_config_flags
)
