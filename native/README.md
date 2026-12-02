# Brick Breaker (raylib, C++)

A native port of the browser game, written in C++17 with
[raylib](https://www.raylib.com/). The TypeScript version in `../src` is the
reference: values in `src/config.h` mirror `CONFIG` in `../src/config.ts`.

## Build (Windows)
Needs CMake and the MSVC C++ build tools. raylib is downloaded by CMake on the
first configure.

```
cmake -S . -B build
cmake --build build --config Release
build\Release\brick_breaker.exe
```

## Controls
Move the mouse to steer the paddle. Click the field to capture the mouse
(Esc releases it). Press **F** to toggle fullscreen.
