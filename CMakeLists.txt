cmake_minimum_required(VERSION 3.22)
project(Monza VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_OSX_ARCHITECTURES "arm64" CACHE STRING "" FORCE)
set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "" FORCE)

include(FetchContent)
option(MONZA_BUILD_PLUGIN "Build the JUCE plugins" ON)
option(MONZA_BUILD_TESTS "Build engine tests" ON)

enable_testing()
add_subdirectory(engine)

if(MONZA_BUILD_PLUGIN)
  FetchContent_Declare(juce
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 8.0.4
    GIT_SHALLOW TRUE)
  FetchContent_MakeAvailable(juce)
  add_subdirectory(plugin)
endif()
