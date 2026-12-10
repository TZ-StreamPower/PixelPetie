# Shared, platform-independent pet logic + sprite data.
add_library(pixelpetie_core STATIC
  src/achievements.cpp
  src/canvas.cpp
  src/pet_engine.cpp
  src/personality.cpp
  src/bubbles.cpp
  src/save_codec.cpp
  src/scene.cpp
  src/generated/item_data.cpp
  src/generated/scene_data.cpp
  src/generated/sprite_data.cpp
)
target_include_directories(pixelpetie_core PUBLIC include)
target_compile_features(pixelpetie_core PUBLIC cxx_std_17)
if(MSVC)
  target_compile_options(pixelpetie_core PRIVATE /W4 /utf-8)
else()
  target_compile_options(pixelpetie_core PRIVATE -Wall -Wextra -Wpedantic)
endif()

if(PIXELPETIE_BUILD_TESTS)
  add_executable(pixelpetie_core_tests tests/test_core.cpp)
  target_link_libraries(pixelpetie_core_tests PRIVATE pixelpetie_core)
  if(MSVC)
    target_compile_options(pixelpetie_core_tests PRIVATE /utf-8)
  endif()
  add_test(NAME core_tests COMMAND pixelpetie_core_tests)
endif()

# Renders PNG previews of the pet + scenes with the real renderer (docs/images).
add_executable(pixelpetie_preview ../tools/render_preview.cpp)
target_link_libraries(pixelpetie_preview PRIVATE pixelpetie_core)
