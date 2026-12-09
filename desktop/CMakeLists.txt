# Desktop app: SDL3 transparent always-on-top window (Windows / macOS / Linux).
include(FetchContent)

set(SDL_SHARED OFF CACHE BOOL "" FORCE)
set(SDL_STATIC ON CACHE BOOL "" FORCE)
set(SDL_TEST_LIBRARY OFF CACHE BOOL "" FORCE)
FetchContent_Declare(SDL3
  GIT_REPOSITORY https://github.com/libsdl-org/SDL.git
  GIT_TAG release-3.4.8
  GIT_SHALLOW TRUE
  SYSTEM)
FetchContent_MakeAvailable(SDL3)

set(PIXELPETIE_DESKTOP_SOURCES
  src/main.cpp
  src/app.cpp
  src/sdl_canvas.cpp
  src/save_file.cpp
)
if(WIN32)
  list(APPEND PIXELPETIE_DESKTOP_SOURCES src/global_input_win.cpp)
elseif(APPLE)
  list(APPEND PIXELPETIE_DESKTOP_SOURCES src/global_input_mac.cpp)
else()
  list(APPEND PIXELPETIE_DESKTOP_SOURCES src/global_input_stub.cpp)
endif()

add_executable(pixelpetie WIN32 MACOSX_BUNDLE ${PIXELPETIE_DESKTOP_SOURCES})
target_link_libraries(pixelpetie PRIVATE pixelpetie_core SDL3::SDL3-static)
if(APPLE)
  target_link_libraries(pixelpetie PRIVATE "-framework ApplicationServices")
  set_target_properties(pixelpetie PROPERTIES
    MACOSX_BUNDLE_BUNDLE_NAME "PixelPetie"
    MACOSX_BUNDLE_GUI_IDENTIFIER "com.streampower.pixelpetie")
endif()
option(PIXELPETIE_TEST_MODE "Testing build: unlimited coins, every asset unlocked" ON)
if(PIXELPETIE_TEST_MODE)
  target_compile_definitions(pixelpetie PRIVATE PIXELPETIE_TEST_MODE=1)
endif()
if(MSVC)
  target_compile_options(pixelpetie PRIVATE /W4 /utf-8)
else()
  target_compile_options(pixelpetie PRIVATE -Wall -Wextra)
endif()
