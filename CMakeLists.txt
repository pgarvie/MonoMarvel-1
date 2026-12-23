cmake_minimum_required(VERSION 3.22)
project(MonoMarvel1 VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
if(MSVC)
  set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
endif()

option(MM1_BUILD_TESTS "Build the DSP unit tests (no JUCE needed)" ON)
option(MM1_TESTS_ONLY  "Only build the DSP tests, do not fetch JUCE" OFF)
option(MM1_BUILD_TOOLS "Build the offscreen UI screenshot tool" OFF)

if(MM1_BUILD_TESTS)
  enable_testing()
  add_executable(mm1_dsp_tests Tests/dsp_tests.cpp)
  target_include_directories(mm1_dsp_tests PRIVATE Source/DSP)
  if(NOT MSVC)
    target_compile_options(mm1_dsp_tests PRIVATE -O2 -Wall -Wextra)
  endif()
  add_test(NAME dsp_tests COMMAND mm1_dsp_tests)
endif()

if(MM1_TESTS_ONLY)
  return()
endif()

include(FetchContent)
FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git GIT_TAG 8.0.12 GIT_SHALLOW ON)
FetchContent_MakeAvailable(JUCE)

juce_add_plugin(MonoMarvel1
  COMPANY_NAME "PLEXIS Labs"
    BUNDLE_ID com.plexislabs.monomarvel1
  PLUGIN_MANUFACTURER_CODE Plxs
  PLUGIN_CODE MoMa
  PRODUCT_NAME "MonoMarvel-1"
  FORMATS VST3 Standalone
  IS_SYNTH TRUE
  NEEDS_MIDI_INPUT TRUE
  VST3_CATEGORIES Instrument Synth
  COPY_PLUGIN_AFTER_BUILD FALSE)

target_sources(MonoMarvel1 PRIVATE Source/PluginProcessor.cpp Source/PluginEditor.cpp)
target_include_directories(MonoMarvel1 PRIVATE Source)
target_compile_definitions(MonoMarvel1 PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_DISPLAY_SPLASH_SCREEN=0)
target_link_libraries(MonoMarvel1 PRIVATE juce::juce_audio_utils juce::juce_audio_processors
  PUBLIC juce::juce_recommended_config_flags)

if(MM1_BUILD_TOOLS)
  juce_add_console_app(mm1_screenshot PRODUCT_NAME "mm1_screenshot")
  target_sources(mm1_screenshot PRIVATE Tools/screenshot.cpp Source/PluginProcessor.cpp Source/PluginEditor.cpp)
  target_include_directories(mm1_screenshot PRIVATE Source)
  target_compile_definitions(mm1_screenshot PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_MODAL_LOOPS_PERMITTED=1)
  target_link_libraries(mm1_screenshot PRIVATE juce::juce_audio_utils juce::juce_audio_processors juce::juce_recommended_config_flags)
  juce_add_console_app(mm1_smoke PRODUCT_NAME "mm1_smoke")
  target_sources(mm1_smoke PRIVATE Tools/plugin_smoke.cpp Source/PluginProcessor.cpp Source/PluginEditor.cpp)
  target_include_directories(mm1_smoke PRIVATE Source)
  target_compile_definitions(mm1_smoke PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_MODAL_LOOPS_PERMITTED=1)
  target_link_libraries(mm1_smoke PRIVATE juce::juce_audio_utils juce::juce_audio_processors juce::juce_recommended_config_flags)
endif()
