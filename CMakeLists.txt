cmake_minimum_required(VERSION 3.15)
project(OLSReverb VERSION 1.0.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(JUCE_BUILD_VST2 OFF CACHE BOOL "" FORCE)
add_compile_definitions(
    JucePlugin_Build_VST=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_FORCE_USE_LEGACY_PARAM_IDS=1
)

if (NOT DEFINED JUCE_DIR)
    message(STATUS "JUCE_DIR not set, defaulting to ../JUCE")
    set(JUCE_DIR "${CMAKE_SOURCE_DIR}/../JUCE")
endif()

add_subdirectory(${JUCE_DIR} JUCE)

juce_add_plugin(OLSReverb
    COMPANY_NAME "OLS"
    BUNDLE_ID     com.ols.reverb
    IS_SYNTH      FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    COPY_PLUGIN_AFTER_BUILD TRUE
    PLUGIN_MANUFACTURER_CODE OLSA
    PLUGIN_CODE OL01
    FORMATS VST3 Standalone 
    PRODUCT_NAME "OLS Reverb")

file(GLOB SRC CONFIGURE_DEPENDS "Source/*.cpp" "Source/*.h")
juce_generate_juce_header(OLSReverb)
target_sources(OLSReverb PRIVATE ${SRC})

if (TARGET OLSReverb_VST3)
    target_compile_definitions(OLSReverb_VST3 PRIVATE
        JucePlugin_Build_VST=0
        JUCE_VST3_CAN_REPLACE_VST2=0
        JUCE_FORCE_USE_LEGACY_PARAM_IDS=1
    )
endif()

if (MSVC)
    target_compile_options(OLSReverb PRIVATE /W4 /permissive-)
else()
    target_compile_options(OLSReverb PRIVATE -Wall -Wextra -Wpedantic)
endif()

target_link_libraries(OLSReverb PRIVATE
    juce::juce_audio_utils
    juce::juce_dsp
)