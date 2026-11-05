cmake_minimum_required(VERSION 3.22)
project(ThunderStudio VERSION 0.1.0 LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
include(CTest)
add_library(thunder_engine Source/ThunderEngine.cpp)
set_target_properties(thunder_engine PROPERTIES POSITION_INDEPENDENT_CODE ON)
target_include_directories(thunder_engine PUBLIC Source)
if(BUILD_TESTING)
  add_executable(dsp_tests tests/DspTests.cpp)
  target_link_libraries(dsp_tests PRIVATE thunder_engine)
  add_test(NAME thunder_dsp COMMAND dsp_tests)
  add_executable(reference_tests tests/ReferenceTests.cpp tests/ReferenceEngine.cpp)
  target_link_libraries(reference_tests PRIVATE thunder_engine)
  target_include_directories(reference_tests PRIVATE tests/shim)
  add_test(NAME upstream_reference COMMAND reference_tests)
  add_library(ebur128_reference STATIC third_party/libebur128/ebur128.c)
  target_include_directories(ebur128_reference PUBLIC third_party/libebur128 PRIVATE third_party/libebur128/queue)
  if(UNIX)
    target_link_libraries(ebur128_reference PUBLIC m)
  endif()
  add_executable(loudness_tests tests/LoudnessTests.cpp)
  target_link_libraries(loudness_tests PRIVATE thunder_engine ebur128_reference)
  add_test(NAME loudness_match COMMAND loudness_tests)
endif()
option(THUNDER_DSP_ONLY "Build DSP tests without GUI dependencies" OFF)
if(THUNDER_DSP_ONLY)
  return()
endif()
include(FetchContent)
set(JUCE_PATH "" CACHE PATH "Optional existing JUCE 8.0.12 checkout")
if(JUCE_PATH)
  add_subdirectory("${JUCE_PATH}" "${CMAKE_BINARY_DIR}/JUCE")
else()
  FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 29396c22c93392d6738e021b83196283d6e4d850 GIT_SHALLOW FALSE)
  FetchContent_MakeAvailable(JUCE)
endif()
juce_add_plugin(ThunderStudio
  COMPANY_NAME "Doornenbal Audio"
  BUNDLE_ID "nl.doornenbal.thunderstudio"
  PLUGIN_MANUFACTURER_CODE Jdau
  PLUGIN_CODE Ths1
  FORMATS VST3
  PRODUCT_NAME "Thunder Studio"
  IS_SYNTH FALSE NEEDS_MIDI_INPUT FALSE NEEDS_MIDI_OUTPUT FALSE
  IS_MIDI_EFFECT FALSE EDITOR_WANTS_KEYBOARD_FOCUS FALSE
  COPY_PLUGIN_AFTER_BUILD FALSE VST3_CATEGORIES Fx Dynamics)
juce_generate_juce_header(ThunderStudio)
target_sources(ThunderStudio PRIVATE Source/Plugin.cpp)
target_compile_definitions(ThunderStudio PUBLIC
  JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0
  JUCE_DISPLAY_SPLASH_SCREEN=0)
target_link_libraries(ThunderStudio PRIVATE thunder_engine juce::juce_audio_utils
  PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)

if(BUILD_TESTING)
  add_executable(plugin_checks tests/PluginChecks.cpp)
  target_include_directories(plugin_checks PRIVATE "${JUCE_MODULES_DIR}")
  target_compile_definitions(plugin_checks PRIVATE JUCE_GLOBAL_MODULE_SETTINGS_INCLUDED=1)
  target_link_libraries(plugin_checks PRIVATE ThunderStudio)
  add_test(NAME plugin_wrapper COMMAND plugin_checks)
  add_executable(level_match_checks tests/LevelMatchChecks.cpp)
  target_include_directories(level_match_checks PRIVATE "${JUCE_MODULES_DIR}")
  target_compile_definitions(level_match_checks PRIVATE JUCE_GLOBAL_MODULE_SETTINGS_INCLUDED=1)
  target_link_libraries(level_match_checks PRIVATE ThunderStudio)
  add_test(NAME level_matching_and_sizes COMMAND level_match_checks)
endif()
