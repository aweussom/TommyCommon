# SPDX-License-Identifier: GPL-3.0-or-later
# viewer - shows the panels of installed VST3 plug-ins silent, or with --sound through the default sound card. Build: pwsh -File common\build.ps1 common\tools\viewer
cmake_minimum_required(VERSION 3.25)
project(viewer VERSION 0.1.0 LANGUAGES C CXX RC)
include(../../cmake/TommyInstrument.cmake)
juce_add_gui_app(viewer PRODUCT_NAME "viewer" COMPANY_NAME "Aweussom")
target_sources(viewer PRIVATE Main.cpp)
target_compile_definitions(viewer PRIVATE JUCE_PLUGINHOST_VST3=1 JUCE_MODAL_LOOPS_PERMITTED=1 JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0)
target_link_libraries(viewer PRIVATE juce::juce_audio_utils juce::juce_gui_basics juce::juce_recommended_config_flags)
add_custom_target(viewer_VST3 DEPENDS viewer) # the name build.ps1 asks for
