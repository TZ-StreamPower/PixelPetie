cmake_minimum_required(VERSION 3.20)
project(PixelPetie VERSION 0.1.0 LANGUAGES C CXX)

option(PIXELPETIE_BUILD_TESTS "Build core unit tests" ON)
option(PIXELPETIE_BUILD_DESKTOP "Build the SDL3 desktop app (downloads SDL3)" ON)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(PIXELPETIE_BUILD_TESTS)
  enable_testing()
endif()

add_subdirectory(core)
if(PIXELPETIE_BUILD_DESKTOP)
  add_subdirectory(desktop)
endif()
