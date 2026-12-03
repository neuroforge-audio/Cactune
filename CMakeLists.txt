cmake_minimum_required(VERSION 3.22)
project(Cactune VERSION 0.1.0 LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(JUCE_DIR "$ENV{HOME}/JUCE" CACHE PATH "JUCE source directory")
if(EXISTS "${JUCE_DIR}/CMakeLists.txt")
  add_subdirectory("${JUCE_DIR}" juce EXCLUDE_FROM_ALL)
else()
  include(FetchContent)
  FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git GIT_TAG 8.0.6 GIT_SHALLOW TRUE)
  FetchContent_MakeAvailable(JUCE)
endif()
juce_add_plugin(Cactune COMPANY_NAME "Prickly Audio" BUNDLE_ID "audio.prickly.cactune"
  PLUGIN_MANUFACTURER_CODE Prky PLUGIN_CODE Cctn PRODUCT_NAME "CACTUNE"
  IS_SYNTH TRUE NEEDS_MIDI_INPUT TRUE NEEDS_MIDI_OUTPUT FALSE
  EDITOR_WANTS_KEYBOARD_FOCUS TRUE COPY_PLUGIN_AFTER_BUILD FALSE
  VST3_CATEGORIES Instrument Synth FORMATS VST3 Standalone)
juce_generate_juce_header(Cactune)
juce_add_binary_data(CactuneArtwork NAMESPACE CactuneArtwork HEADER_NAME CactuneArtwork.h
  SOURCES Assets/cactus-singer-cutouts.png Assets/desert-stage.png)
# Embed the scene in the plugin and expose its generated header to the character.
target_link_libraries(Cactune PRIVATE "$<LINK_ONLY:CactuneArtwork>")
add_dependencies(Cactune CactuneArtwork)
set_property(SOURCE Source/UI/CactusCharacter.cpp APPEND PROPERTY INCLUDE_DIRECTORIES
  "$<TARGET_PROPERTY:CactuneArtwork,INTERFACE_INCLUDE_DIRECTORIES>")
target_sources(Cactune PRIVATE Source/PluginProcessor.cpp Source/PluginEditor.cpp
  Source/UI/CactusCharacter.cpp Source/Presets/PresetManager.cpp)
target_compile_definitions(Cactune PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)
target_link_libraries(Cactune PRIVATE juce::juce_audio_utils PUBLIC juce::juce_recommended_config_flags)
include(CTest)
if(BUILD_TESTING)
  add_executable(CactuneTests Tests/DSPTests.cpp)
  set_target_properties(CactuneTests PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/CactuneTests_artefacts/$<CONFIG>")
  target_compile_definitions(CactuneTests PRIVATE JucePlugin_Build_Standalone=1)
  target_include_directories(CactuneTests PRIVATE Source "$<TARGET_PROPERTY:Cactune,INCLUDE_DIRECTORIES>")
  target_link_libraries(CactuneTests PRIVATE Cactune)
  if(UNIX AND NOT APPLE)
    target_sources(CactuneTests PRIVATE Tests/AllocationAudit.cpp)
    target_compile_definitions(CactuneTests PRIVATE CACTUNE_ALLOCATION_AUDIT=1)
    target_link_options(CactuneTests PRIVATE -Wl,--wrap=malloc -Wl,--wrap=calloc -Wl,--wrap=realloc)
  endif()
  add_test(NAME CactuneDSP COMMAND CactuneTests)
  find_path(CACTUNE_VST3_SDK pluginterfaces/vst/ivstcomponent.h HINTS
    "${JUCE_DIR}/modules/juce_audio_processors_headless/format_types/VST3_SDK"
    "${JUCE_DIR}/modules/juce_audio_processors/format_types/VST3_SDK"
    "${juce_SOURCE_DIR}/modules/juce_audio_processors/format_types/VST3_SDK")
  if(CACTUNE_VST3_SDK AND UNIX AND NOT APPLE)
    add_executable(CactuneVST3Smoke Tests/VST3Smoke.cpp)
    target_include_directories(CactuneVST3Smoke PRIVATE "${CACTUNE_VST3_SDK}")
    target_link_libraries(CactuneVST3Smoke PRIVATE ${CMAKE_DL_LIBS})
    add_dependencies(CactuneVST3Smoke Cactune_VST3)
    add_test(NAME CactuneVST3 COMMAND CactuneVST3Smoke "$<TARGET_FILE:Cactune_VST3>")
  endif()
endif()
get_target_property(CACTUNE_VST3_BUNDLE Cactune_VST3 JUCE_PLUGIN_ARTEFACT_FILE)
file(GENERATE OUTPUT "${CMAKE_BINARY_DIR}/artifacts-$<CONFIG>.txt" CONTENT
  "Standalone: $<TARGET_FILE:Cactune_Standalone>\nVST3 bundle: ${CACTUNE_VST3_BUNDLE}\nVST3 binary: $<TARGET_FILE:Cactune_VST3>\n")
install(DIRECTORY "${CACTUNE_VST3_BUNDLE}" DESTINATION .)
