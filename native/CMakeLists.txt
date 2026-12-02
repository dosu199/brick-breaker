cmake_minimum_required(VERSION 3.24)
project(brick_breaker LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Link the C/C++ runtime into the exe (for raylib and Box2D too), so the game
# runs on a PC without the Visual C++ redistributable.
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
if(MSVC)
  # The source files are UTF-8 (the UI uses a few symbols like × and ·).
  add_compile_options(/utf-8)
endif()

# raylib is downloaded and built with the project, so nothing needs installing.
include(FetchContent)
set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(BUILD_GAMES OFF CACHE BOOL "" FORCE)
if(EMSCRIPTEN)
  set(PLATFORM Web CACHE STRING "" FORCE)  # raylib for the browser (WebGL)
endif()
FetchContent_Declare(
  raylib
  GIT_REPOSITORY https://github.com/raysan5/raylib.git
  GIT_TAG 5.5
  GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(raylib)

# Box2D, only for the cosmetic brick debris: gameplay never touches it.
set(BOX2D_SAMPLES OFF CACHE BOOL "" FORCE)
set(BOX2D_BENCHMARKS OFF CACHE BOOL "" FORCE)
set(BOX2D_DOCS OFF CACHE BOOL "" FORCE)
set(BOX2D_UNIT_TESTS OFF CACHE BOOL "" FORCE)
set(BOX2D_VALIDATE OFF CACHE BOOL "" FORCE)
set(BOX2D_AVX2 OFF CACHE BOOL "" FORCE)  # so the release build runs on any x64 CPU
FetchContent_Declare(
  box2d
  GIT_REPOSITORY https://github.com/erincatto/box2d.git
  GIT_TAG v3.0.0
  GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(box2d)

# Everything but main.cpp, shared by the game and the tests.
add_library(game_core STATIC
  src/ball.cpp
  src/bricks.cpp
  src/collision.cpp
  src/debris.cpp
  src/draw.cpp
  src/game.cpp
  src/paddle.cpp
  src/particles.cpp
  src/powerup.cpp
  src/relics.cpp
  src/sprites.cpp
)
target_include_directories(game_core PUBLIC src)
target_link_libraries(game_core PUBLIC raylib box2d)

add_executable(brick_breaker src/main.cpp src/storage.cpp)
target_link_libraries(brick_breaker PRIVATE game_core)
if(EMSCRIPTEN)
  # The web build: brick_breaker.html/.js/.wasm/.data, with the assets packed
  # into the .data file and served from /assets.
  set_target_properties(brick_breaker PROPERTIES SUFFIX ".html")
  target_link_options(brick_breaker PRIVATE
    -sUSE_GLFW=3 -sALLOW_MEMORY_GROWTH=1 -sFORCE_FILESYSTEM=1
    --preload-file ${CMAKE_CURRENT_SOURCE_DIR}/assets@/assets
    --shell-file ${CMAKE_CURRENT_SOURCE_DIR}/web/shell.html)
  set_property(TARGET brick_breaker APPEND PROPERTY LINK_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/web/shell.html)
  return()  # no tests in the browser
endif()

# The sprites (rendered from ../img by tools/svg-to-png.ps1) go next to the exe.
add_custom_command(TARGET brick_breaker POST_BUILD
  COMMAND ${CMAKE_COMMAND} -E copy_directory ${CMAKE_CURRENT_SOURCE_DIR}/assets $<TARGET_FILE_DIR:brick_breaker>/assets)

# Plays the game with no window to check the rules: ctest -C Release
enable_testing()
add_executable(smoke_test tests/smoke_test.cpp)
target_link_libraries(smoke_test PRIVATE game_core)
add_test(NAME smoke_test COMMAND smoke_test)

# Unit tests, ported from ../tests/*.test.js.
FetchContent_Declare(
  doctest
  GIT_REPOSITORY https://github.com/doctest/doctest.git
  GIT_TAG v2.4.11
  GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(doctest)
add_executable(unit_tests tests/doctest_main.cpp tests/spin_test.cpp tests/powerup_test.cpp tests/relic_test.cpp tests/debris_test.cpp tests/juice_test.cpp)
target_link_libraries(unit_tests PRIVATE game_core doctest::doctest)
add_test(NAME unit_tests COMMAND unit_tests)

if(MSVC)
  target_compile_options(game_core PRIVATE /W4 /permissive-)
  target_compile_options(brick_breaker PRIVATE /W4 /permissive-)
  # No console window in release builds.
  set_target_properties(brick_breaker PROPERTIES
    LINK_FLAGS_RELEASE "/SUBSYSTEM:WINDOWS /ENTRY:mainCRTStartup")
else()
  target_compile_options(brick_breaker PRIVATE -Wall -Wextra)
endif()
