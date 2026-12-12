cmake_minimum_required(VERSION 3.22)
project(Sluchownia VERSION 0.1.0)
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

option(SLUCH_BUILD_TESTS "Build offline tests" OFF)

juce_add_gui_app(Sluchownia
  PRODUCT_NAME "Sluchownia"
  COMPANY_NAME "K&G Grzegorz Stec"
  BUNDLE_ID "pl.kg.sluchownia"
  VERSION 0.1.0
  MICROPHONE_PERMISSION_ENABLED TRUE
  MICROPHONE_PERMISSION_TEXT "Sluchownia potrzebuje wejscia audio, zeby odbierac muzyke (np. ze Spotify przez BlackHole).")

target_sources(Sluchownia PRIVATE Source/Main.cpp Source/MainComponent.cpp)
target_compile_definitions(Sluchownia PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_APPLICATION_NAME_STRING="$<TARGET_PROPERTY:Sluchownia,JUCE_PRODUCT_NAME>" JUCE_APPLICATION_VERSION_STRING="$<TARGET_PROPERTY:Sluchownia,JUCE_VERSION>")
target_link_libraries(Sluchownia PRIVATE juce::juce_audio_utils juce::juce_audio_devices juce::juce_gui_extra
  PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)

if(SLUCH_BUILD_TESTS)
  juce_add_console_app(SluchTests PRODUCT_NAME "SluchTests")
  target_sources(SluchTests PRIVATE Tests/Tests.cpp Source/MainComponent.cpp)
  target_include_directories(SluchTests PRIVATE Source)
  target_compile_definitions(SluchTests PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0)
  target_link_libraries(SluchTests PRIVATE juce::juce_audio_utils juce::juce_audio_devices juce::juce_gui_extra)
endif()
