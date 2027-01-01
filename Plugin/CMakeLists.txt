# ==============================================================================
#  Axeia Vocal by Aklatan Ni Pepe V3 - vocal channel strip plugin
#
#  Windows : VST3 (64-bit, static MSVC runtime)
#  macOS   : VST3 + AU (Universal Binary: x86_64 + arm64)
#
#  Expected layout:
#      <root>/JUCE/      JUCE framework
#      <root>/Plugin/    this file, plus Source/
#
#  Windows:  cmake -S Plugin -B Plugin/build -A x64
#            cmake --build Plugin/build --config Release
#  macOS:    cmake -S Plugin -B Plugin/build -G Xcode
#            cmake --build Plugin/build --config Release
#
#  Output:   Plugin/build/AxeiaVocal_artefacts/Release/
# ==============================================================================

cmake_minimum_required(VERSION 3.22)

# ------------------------------------------------------------------------------
#  Platform settings. These must come before project().
#  They are ignored on platforms they don't apply to.
# ------------------------------------------------------------------------------
set(CMAKE_OSX_ARCHITECTURES "x86_64;arm64" CACHE STRING "macOS architectures (Universal Binary)")
set(CMAKE_OSX_DEPLOYMENT_TARGET "10.13" CACHE STRING "Minimum supported macOS version")

project(AxeiaVocal VERSION 1.0.0 LANGUAGES C CXX)

if(APPLE)
    enable_language(OBJC OBJCXX)
endif()

# Link the MSVC runtime statically (/MT, or /MTd in Debug), so end users don't
# need the Visual C++ Redistributable. This must be set before JUCE is added, so
# that every target uses the same runtime.
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_CXX_VISIBILITY_PRESET hidden)
set(CMAKE_VISIBILITY_INLINES_HIDDEN ON)

# Single-config generators (Ninja, Makefiles) have no build type by default.
get_property(AXEIAVOCAL_MULTI_CONFIG GLOBAL PROPERTY GENERATOR_IS_MULTI_CONFIG)
if(NOT AXEIAVOCAL_MULTI_CONFIG AND NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

if(WIN32 AND NOT CMAKE_SIZEOF_VOID_P EQUAL 8)
    message(FATAL_ERROR "Axeia Vocal is 64-bit only. Configure with: -A x64")
endif()

# ------------------------------------------------------------------------------
#  Product identity
#
#  Set these before the first public release and never change them afterwards:
#  DAWs use them to find the plugin in saved sessions.
#  Both codes are exactly 4 characters. For GarageBand, the manufacturer code
#  must be one uppercase letter followed by three lowercase letters.
# ------------------------------------------------------------------------------
set(AXEIAVOCAL_COMPANY_NAME      "Aklatan Ni Pepe V3")
set(AXEIAVOCAL_BUNDLE_ID         "com.aklatannipepev3.axeiavocal")
set(AXEIAVOCAL_MANUFACTURER_CODE "Anpv")
set(AXEIAVOCAL_PLUGIN_CODE       "Axvc")

# ------------------------------------------------------------------------------
#  JUCE
# ------------------------------------------------------------------------------
get_filename_component(AXEIAVOCAL_JUCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/../JUCE" ABSOLUTE)

if(NOT EXISTS "${AXEIAVOCAL_JUCE_DIR}/CMakeLists.txt")
    message(FATAL_ERROR
        "JUCE was not found at: ${AXEIAVOCAL_JUCE_DIR}\n"
        "Place the JUCE folder next to the Plugin folder.")
endif()

# JUCE is outside this source tree, so it needs an explicit binary directory.
add_subdirectory("${AXEIAVOCAL_JUCE_DIR}" "${CMAKE_CURRENT_BINARY_DIR}/JUCE" EXCLUDE_FROM_ALL)

# ------------------------------------------------------------------------------
#  Plugin target
# ------------------------------------------------------------------------------
set(AXEIAVOCAL_FORMATS VST3)
if(APPLE)
    list(APPEND AXEIAVOCAL_FORMATS AU)
endif()

juce_add_plugin(AxeiaVocal
    PRODUCT_NAME                "AxeiaVocal"   # file name
    PLUGIN_NAME                 "Axeia Vocal"  # name shown in the DAW
    DESCRIPTION                 "Vocal Channel Strip"
    VERSION                     "${PROJECT_VERSION}"
    COMPANY_NAME                "${AXEIAVOCAL_COMPANY_NAME}"
    BUNDLE_ID                   "${AXEIAVOCAL_BUNDLE_ID}"
    PLUGIN_MANUFACTURER_CODE    "${AXEIAVOCAL_MANUFACTURER_CODE}"
    PLUGIN_CODE                 "${AXEIAVOCAL_PLUGIN_CODE}"
    FORMATS                     ${AXEIAVOCAL_FORMATS}
    VST3_CATEGORIES             Fx Dynamics EQ
    AU_MAIN_TYPE                kAudioUnitType_Effect
    IS_SYNTH                    FALSE
    NEEDS_MIDI_INPUT            FALSE
    NEEDS_MIDI_OUTPUT           FALSE
    IS_MIDI_EFFECT              FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    COPY_PLUGIN_AFTER_BUILD     FALSE)

# Makes #include <JuceHeader.h> available.
juce_generate_juce_header(AxeiaVocal)

set(AXEIAVOCAL_SOURCES
    Source/PluginProcessor.h
    Source/PluginProcessor.cpp
    Source/PluginEditor.h
    Source/PluginEditor.cpp
    Source/ArtistPresets.h
    Source/CustomLookAndFeel.h)

target_sources(AxeiaVocal PRIVATE ${AXEIAVOCAL_SOURCES})
source_group(TREE "${CMAKE_CURRENT_SOURCE_DIR}" FILES ${AXEIAVOCAL_SOURCES})

target_include_directories(AxeiaVocal PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/Source")

target_compile_features(AxeiaVocal PUBLIC cxx_std_17)

target_compile_definitions(AxeiaVocal PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0)

if(MSVC)
    # Read sources as UTF-8 and build on all CPU cores.
    target_compile_options(AxeiaVocal PRIVATE /utf-8 /MP)
endif()

target_link_libraries(AxeiaVocal
    PRIVATE
        juce::juce_audio_basics
        juce::juce_audio_processors
        juce::juce_audio_utils
        juce::juce_core
        juce::juce_data_structures
        juce::juce_dsp
        juce::juce_events
        juce::juce_graphics
        juce::juce_gui_basics
        juce::juce_gui_extra
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)
