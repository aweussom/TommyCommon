# SPDX-License-Identifier: GPL-3.0-or-later
# TommyInstrument.cmake - builds an instrument from the shared shell: Windows 11 with MSVC (common/build.ps1), Linux with
# GCC/Clang (cmake directly; the pi branch).
#
#   include(../../common/cmake/TommyInstrument.cmake)
#   tommy_instrument(TommyEPiano CODE TmTn ENGINE <library target> SOURCES product/Product.cpp)
set(TOMMY_COMMON "${CMAKE_CURRENT_LIST_DIR}/..")
set(JUCE_DIR "${TOMMY_COMMON}/../../JUCE" CACHE PATH "The JUCE checkout (9.0.5)")
if(MSVC)
  set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>") # no redistributable to install
endif()
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_POLICY_DEFAULT_CMP0091 NEW)
option(TOMMY_TESTS "Build the test program" ON)

add_subdirectory("${JUCE_DIR}" juce EXCLUDE_FROM_ALL)

# the options of a sound engine's library: AVX2 (every Windows 11 machine has it), no fast math, no warnings of the plug-in's (the engines are other people's code)
function(tommy_engine_options target)
  target_compile_definitions(${target} PRIVATE _CRT_SECURE_NO_WARNINGS _USE_MATH_DEFINES NOMINMAX)
  target_compile_options(${target} PRIVATE /utf-8 /fp:precise /arch:AVX2 /bigobj /W0)
  target_include_directories(${target} PUBLIC "${TOMMY_COMMON}/api")
endfunction()

function(tommy_instrument name)
  # the user's name for it: TommyEPiano is Wepiano (2026-12-30). The folder and the CMake target keep the old one.
  # One made after that day has the new name from the start (Wacoustic) and keeps it.
  if(name MATCHES "^W[a-z]")
    set(product "${name}")
  else()
    string(REGEX REPLACE "^Tommy" "" rest "${name}")
    string(TOLOWER "${rest}" rest)
    set(product "W${rest}")
  endif()
  cmake_parse_arguments(T "" "CODE;ENGINE" "SOURCES" ${ARGN})

  # the MK8 preamp and effect chain (namespace pmp)
  add_library(mk8fx STATIC "${TOMMY_COMMON}/fx/src/core/mk8_fx.cpp")
  target_include_directories(mk8fx SYSTEM PUBLIC "${TOMMY_COMMON}/fx/src")
  tommy_engine_options(mk8fx)

  juce_add_binary_data(TommyAssets SOURCES "${TOMMY_COMMON}/assets/fonts/Inter-Regular.ttf"
    "${TOMMY_COMMON}/assets/fonts/Inter-Medium.ttf" "${TOMMY_COMMON}/assets/fonts/Inter-SemiBold.ttf")

  juce_add_plugin(${name}
    PRODUCT_NAME "${product}" COMPANY_NAME "Aweussom" BUNDLE_ID "com.aweussom.${name}"
    PLUGIN_MANUFACTURER_CODE Awsm PLUGIN_CODE ${T_CODE}
    FORMATS VST3 VST3_CATEGORIES Instrument Synth
    IS_SYNTH TRUE NEEDS_MIDI_INPUT TRUE NEEDS_MIDI_OUTPUT FALSE IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE COPY_PLUGIN_AFTER_BUILD FALSE)

  # the plug-in and the tests compile the same sources
  add_library(TommyShell INTERFACE)
  file(GLOB shell CONFIGURE_DEPENDS "${TOMMY_COMMON}/source/*.cpp")
  target_sources(TommyShell INTERFACE ${shell} ${T_SOURCES})
  target_include_directories(TommyShell INTERFACE "${TOMMY_COMMON}/source" "${TOMMY_COMMON}/api")
  target_compile_options(TommyShell INTERFACE /utf-8 /Zc:__cplusplus /Zc:preprocessor /bigobj)
  target_compile_definitions(TommyShell INTERFACE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0
    VERSION="${PROJECT_VERSION}")
  target_link_libraries(TommyShell INTERFACE ${T_ENGINE} mk8fx TommyAssets juce::juce_audio_utils juce::juce_audio_processors
    juce::juce_dsp juce::juce_gui_basics juce::juce_gui_extra juce::juce_recommended_config_flags)
  target_link_libraries(${name} PRIVATE TommyShell)
  # into the DLL itself: ${name} is a static library, and a linker takes no resource out of one
  target_sources(${name}_VST3 PRIVATE ${TOMMY_RESOURCES})

  if(TOMMY_TESTS)
    include(FetchContent)
    FetchContent_Declare(Catch2 GIT_REPOSITORY https://github.com/catchorg/Catch2.git GIT_TAG v3.8.1 GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(Catch2)
    file(GLOB tests CONFIGURE_DEPENDS "${TOMMY_COMMON}/tests/*.cpp" "${CMAKE_CURRENT_SOURCE_DIR}/tests/*.cpp")
    add_executable(Tests ${tests} ${TOMMY_RESOURCES})
    target_link_libraries(Tests PRIVATE TommyShell Catch2::Catch2)
    target_compile_definitions(Tests PRIVATE JucePlugin_Name="${product}" JUCE_STANDALONE_APPLICATION=0
      JUCE_MODAL_LOOPS_PERMITTED=1 _CRT_SECURE_NO_WARNINGS)
    enable_testing()
    add_test(NAME ${name} COMMAND Tests)
  endif()
endfunction()
include("${CMAKE_CURRENT_LIST_DIR}/HybridEngine.cmake")
