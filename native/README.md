# Brick Breaker (raylib, C++)

A native port of the browser game, written in C++17 with
[raylib](https://www.raylib.com/). The TypeScript version in `../src` is the
reference: values in `src/config.h` mirror `CONFIG` in `../src/config.ts`.

## Build (Windows)
Needs the Visual Studio 2022 Build Tools (C++ workload). Run these from
"Developer PowerShell for VS 2022", where `cmake` is on the PATH. raylib is
downloaded by CMake on the first configure, which takes a few minutes.

```
cmake -S . -B build
cmake --build build --config Release
build\Release\brick_breaker.exe
```

Or run `.\play.ps1` from any PowerShell: it finds cmake, rebuilds if the code
changed and starts the game. To have a plain `play` command everywhere, add
this to your PowerShell profile (`notepad $PROFILE`):

```
function play { & "C:\path\to\brick-breaker\native\play.ps1" @args }
```

## Test
`tests/spin_test.cpp` and `tests/powerup_test.cpp` port the rules from
`../tests/spin.test.js` and `../tests/gameplay.test.js` with
[doctest](https://github.com/doctest/doctest). `tests/smoke_test.cpp` plays
the game with no window: an autopilot keeps the paddle under the ball and
checks that bricks break, levels clear and a missed ball costs a life.

```
build\Release\unit_tests.exe
build\Release\smoke_test.exe
```

## Ported so far
Paddle, ball, brick grid and layout for all five level maps, armored bricks
with cracks, collision, score, lives, moving on to the next level, and spin
(curving flight, bounce push, marker, aura, trail, readout and spin blast),
and all nine power-ups (expand, shrink, slow, fast, magnet, reverse, fireball,
barrier, extra life) with their badges drawn from the `../img/pu-*.svg` paths.
Not yet: relics, combos, particles, starfield and sprites.

## Controls
Move the mouse to steer the paddle and click to launch the ball. The first
click also captures the mouse (Esc releases it). Press **F** to toggle
fullscreen.
