# Shared, platform-independent pet logic + sprite data.
add_library(pixelpetie_core STATIC
  src/achievements.cpp
  src/canvas.cpp
  src/pet_engine.cpp
  src/personality.cpp
  src/office.cpp
  src/office_c.cpp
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

  add_executable(pixelpetie_office_tests tests/test_office.cpp)
  target_link_libraries(pixelpetie_office_tests PRIVATE pixelpetie_core)
  if(MSVC)
    target_compile_options(pixelpetie_office_tests PRIVATE /utf-8)
  endif()
  add_test(NAME office_tests COMMAND pixelpetie_office_tests)
endif()

# Balancing simulator for the Cubiclings economy (docs/prd/cubiclings-ios-v1.md).
add_executable(pixelpetie_office_sim ../tools/office_sim.cpp)
target_link_libraries(pixelpetie_office_sim PRIVATE pixelpetie_core)

# Renders PNG previews of the pet + scenes with the real renderer (docs/images).
add_executable(pixelpetie_preview ../tools/render_preview.cpp)
target_link_libraries(pixelpetie_preview PRIVATE pixelpetie_core)
