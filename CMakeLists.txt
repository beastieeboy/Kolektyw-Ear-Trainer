cmake_minimum_required(VERSION 3.22)
project(KolektywEarTrainer VERSION 0.11.0)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(APPLE)
  set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "" FORCE)
endif()

if(EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/JUCE/CMakeLists.txt)
  add_subdirectory(JUCE)
else()
  include(FetchContent)
  FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git GIT_TAG 8.0.4 GIT_SHALLOW TRUE)
  FetchContent_MakeAvailable(JUCE)
endif()

juce_add_binary_data(KetAssets SOURCES Resources/logo_white.svg)
set_target_properties(KetAssets PROPERTIES POSITION_INDEPENDENT_CODE ON)

option(SLUCH_BUILD_TESTS "Build offline tests" OFF)

juce_add_gui_app(EarTrainer
  PRODUCT_NAME "Kolektyw Ear Trainer"
  ICON_BIG "${CMAKE_CURRENT_SOURCE_DIR}/Assets/icon.png"
  COMPANY_NAME "K&G Grzegorz Stec"
  BUNDLE_ID "pl.kg.kolektyw-ear-trainer"
  VERSION ${PROJECT_VERSION}
  MICROPHONE_PERMISSION_ENABLED TRUE
  MICROPHONE_PERMISSION_TEXT "Kolektyw Ear Trainer potrzebuje wejscia audio, zeby odbierac muzyke (np. ze Spotify przez BlackHole)."
  PLIST_TO_MERGE "<plist><dict><key>NSAppleEventsUsageDescription</key><string>Kolektyw Ear Trainer steruje Spotify: przewijanie, poprzedni i nastepny utwor, play/pauza.</string></dict></plist>")

target_sources(EarTrainer PRIVATE Source/Main.cpp Source/MainComponent.cpp)
if(APPLE)
  target_sources(EarTrainer PRIVATE Source/Vibrancy.mm Source/AppleScript.mm Source/AudioDevices.mm)
  target_link_libraries(EarTrainer PRIVATE "-framework AVFoundation")
endif()
target_compile_definitions(EarTrainer PRIVATE KET_VERSION="${PROJECT_VERSION}" JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_APPLICATION_NAME_STRING="$<TARGET_PROPERTY:EarTrainer,JUCE_PRODUCT_NAME>" JUCE_APPLICATION_VERSION_STRING="$<TARGET_PROPERTY:EarTrainer,JUCE_VERSION>")
target_link_libraries(EarTrainer PRIVATE KetAssets juce::juce_audio_utils juce::juce_audio_devices juce::juce_gui_extra
  PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)

if(SLUCH_BUILD_TESTS)
  juce_add_console_app(SluchTests PRODUCT_NAME "SluchTests")
  target_sources(SluchTests PRIVATE Tests/Tests.cpp Source/MainComponent.cpp)
  if(APPLE)
    target_sources(SluchTests PRIVATE Source/AppleScript.mm Source/AudioDevices.mm)
    target_link_libraries(SluchTests PRIVATE "-framework AVFoundation")
  endif()
  target_include_directories(SluchTests PRIVATE Source)
  target_compile_definitions(SluchTests PRIVATE KET_VERSION="${PROJECT_VERSION}" JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0)
  target_link_libraries(SluchTests PRIVATE KetAssets juce::juce_audio_utils juce::juce_audio_devices juce::juce_gui_extra)
endif()
