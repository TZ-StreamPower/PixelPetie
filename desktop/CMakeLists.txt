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
  src/app_pointer.cpp
  src/menu_icons.cpp
  src/weather.cpp
  src/sdl_canvas.cpp
  src/save_file.cpp
  src/desktop_settings.cpp
  src/pixel_font.cpp
  src/popup_menu.cpp
  src/generated/pixel_font_data.cpp
)
if(WIN32)
  list(APPEND PIXELPETIE_DESKTOP_SOURCES src/global_input_win.cpp)
elseif(APPLE)
  list(APPEND PIXELPETIE_DESKTOP_SOURCES src/global_input_mac.cpp)
else()
  list(APPEND PIXELPETIE_DESKTOP_SOURCES src/global_input_stub.cpp)
endif()

add_executable(pixelpetie WIN32 MACOSX_BUNDLE ${PIXELPETIE_DESKTOP_SOURCES})
# Test builds start new pets in sandbox mode (unlimited coins, everything unlocked).
option(PIXELPETIE_SANDBOX "Desktop app: new pets start in sandbox/test mode" ON)
if(PIXELPETIE_SANDBOX)
  target_compile_definitions(pixelpetie PRIVATE PIXELPETIE_SANDBOX=1)
endif()
target_link_libraries(pixelpetie PRIVATE pixelpetie_core SDL3::SDL3-static)
if(APPLE)
  target_link_libraries(pixelpetie PRIVATE "-framework ApplicationServices")
  set_target_properties(pixelpetie PROPERTIES
    MACOSX_BUNDLE_BUNDLE_NAME "PixelPetie"
    MACOSX_BUNDLE_GUI_IDENTIFIER "com.streampower.pixelpetie")
endif()
if(MSVC)
  target_compile_options(pixelpetie PRIVATE /W4 /utf-8)
else()
  target_compile_options(pixelpetie PRIVATE -Wall -Wextra)
endif()
