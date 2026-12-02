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

## Release
`.	oolspackage.ps1` builds a release, runs the tests and zips the game with
its assets into `distBrickBreaker-windows-x64.zip`. The runtime is linked
statically, so it runs on any 64-bit Windows 10/11 PC without installing
anything.

## Web
`.	oolsuild-web.ps1` compiles the same code to WebAssembly with
[Emscripten](https://emscripten.org/) into `distweb` (about 1.5 MB in all).
It needs the Emscripten SDK in `%LOCALAPPDATA%msdk`; the top of the script
says how to install it. Browsers won't run it from `file://`, so serve the
folder: `.	oolsuild-web.ps1 -Serve` builds it and serves it on
http://localhost:8080. Upload `distweb` to any static host to share it.
The browser has no Segoe UI, so the web build uses the bundled
[Inter](https://github.com/rsms/inter) font (`assets/fonts`, SIL Open Font
License).

## Test
`tests/spin_test.cpp`, `tests/powerup_test.cpp` and `tests/relic_test.cpp`
port the rules from `../tests/spin.test.js`, `../tests/gameplay.test.js`,
`../tests/relics.test.js` and `../tests/particles.test.js`, and
`tests/debris_test.cpp` and `tests/juice_test.cpp` check the debris and the
new effects, all with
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
all nine power-ups (expand, shrink, slow, fast, magnet, reverse, fireball,
barrier, extra life),
all thirteen relics with the pick screen between levels, the combo
multiplier, sparks and the starfield. New in this version: broken bricks shatter into
shards that bounce off the walls and the paddle, simulated with
[Box2D](https://box2d.org/) (only for looks; the ball never touches them).
Also new: each level's bricks drop in and bounce into place (click to skip),
the combo label cracks apart when the combo resets, the wall collapses at
game over, and the field shakes on big hits. Everything is drawn with the sprites from
`../img`, rendered to PNG in `assets/` by `tools/svg-to-png.ps1` (run it
again after changing an SVG; it needs Chrome or Edge). The best score and the shake setting are kept in
`%APPDATA%\BrickBreaker`.

## Controls
Move the mouse to steer the paddle and click to launch the ball. The first
click also captures the mouse (Esc releases it). Between levels, click a
card or press **1**-**3** to pick a relic. **P** pauses (so does switching to
another window), **S** turns screen shake on or off (remembered) and **F**
toggles fullscreen.
