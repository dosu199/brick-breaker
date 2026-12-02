#pragma once

#include <array>
#include <string_view>

#include "raylib.h"

// Mirrors CONFIG in src/config.ts. Values are in game units; the play field is
// always 800x960 and gets scaled to fit the window. Speeds are per 60 Hz tick.
namespace config {

constexpr float pi = 3.14159265358979f;

namespace view {
constexpr float width = 800;
constexpr float height = 960;
}  // namespace view

// The layout around the field, from css/style.css (--gutter, --panel-min).
namespace layout {
constexpr float gutter = 24;
constexpr float panelMin = 170;
constexpr Color background = {0x02, 0x03, 0x0a, 255};
constexpr Color fieldBorder = {148, 163, 184, 36};
constexpr Color text = {0xe2, 0xe8, 0xf0, 255};
constexpr Color muted = {0x64, 0x74, 0x8b, 255};
constexpr Color subtle = {0x94, 0xa3, 0xb8, 255};
constexpr Color accent = {0x22, 0xd3, 0xee, 255};
constexpr Color title = {0xf8, 0xfa, 0xfc, 255};
}  // namespace layout

namespace paddle {
constexpr float width = 100;
constexpr float height = 12;
constexpr float bottomMargin = 10;
constexpr Color color = {0x63, 0x66, 0xf1, 255};
constexpr Color glowColor = {0x22, 0xd3, 0xee, 255};
constexpr Color reversedGlowColor = {0xef, 0x44, 0x44, 255};
constexpr float glowBlur = 12;
}  // namespace paddle

namespace ball {
constexpr float radius = 8;
constexpr float speed = 7.5f;
constexpr float maxBounceAngle = pi / 3;
constexpr Color color = {0xa5, 0xf3, 0xfc, 255};
constexpr Color glowColor = {0x22, 0xd3, 0xee, 255};
constexpr Color fireballColor = {0xfb, 0x92, 0x3c, 255};
constexpr Color fireballGlowColor = {0xf9, 0x73, 0x16, 255};
constexpr float glowBlur = 14;
}  // namespace ball

// Spin is how sharply the ball curves: how many radians its direction turns
// for each unit it travels. Positive spin is clockwise on screen, and the
// ball's path turns the same way it spins. A paddle hit sets the spin from the
// paddle's speed; a paddle moving right spins the ball counter-clockwise, so a
// ball going up curves to the left. Spin never fades in flight. A bounce rubs
// the spinning surface on what it hits and the friction pushes the ball along
// it, then the spin weakens by `bounceFactor`. See src/config.ts for the
// reasoning behind each number.
namespace spin {
constexpr float max = 1.0f / 250;     // at full spin the ball flies a circle of radius 250
constexpr float fullSpeed = 10;       // paddle speed that gives about 76% of max (tanh)
constexpr float spinLaunchSpeed = 6;  // faster paddles send the ball straight up
constexpr float bounceFactor = 0.7f;  // a bounce keeps this much of the spin
constexpr float bounceKick = 0.6f;    // push along the surface at full spin, as a share of speed
constexpr float minSpin = 0.0002f;    // weaker spin is dropped
// Paddle speed is averaged over this many ticks (about 83 ms).
constexpr int paddleWindow = 5;
// When a bounce takes the last of the spin, at least this much of the speed
// is kept vertical, so the ball can't bounce sideways between the walls forever.
constexpr float minVerticalRatio = 0.38f;
// How fast the marker line on the ball turns at full spin, in radians per tick.
constexpr float visualTurn = 1.2f;
constexpr int readoutTicks = 72;  // 1200 ms: how long the spin readout stays up

// A spinning ball that hits a brick explodes and hits every other brick
// within `maxRadius x spin strength` for `damage`. Spin weaker than
// `minStrength` (a share of `max`) doesn't explode.
namespace blast {
constexpr float minStrength = 0.2f;
constexpr float maxRadius = 120;
constexpr int damage = 1;
constexpr Color color = {0xe8, 0x79, 0xf9, 255};
constexpr int ringTicks = 18;  // how long the blast ring shows
}  // namespace blast

constexpr Color markerColor = {0x0f, 0x17, 0x2a, 255};  // dark, because the ball is white in the middle
constexpr Color auraColor = {0xe8, 0x79, 0xf9, 255};
constexpr int trailLength = 10;
constexpr Color trailColor = {0xe8, 0x79, 0xf9, 255};
}  // namespace spin

namespace bricks {
constexpr float height = 20;
constexpr float minHeight = 8;
constexpr float maxWidth = 110;
constexpr float gapRatio = 0.1f;
// Empty space kept between the lowest brick row and the top of the paddle;
// maps with many rows get thinner bricks rather than eating into it.
constexpr float minPaddleGap = 560;
constexpr float padding = 7;
constexpr float offsetTop = 50;  // room above the bricks for the ball to get in behind them
constexpr float sideMargin = 20;
constexpr int points = 10;
constexpr std::array<Color, 5> colors = {{
    {0xff, 0x2e, 0x88, 255},
    {0xb1, 0x4b, 0xff, 255},
    {0x5b, 0x6c, 0xff, 255},
    {0x00, 0xc2, 0xff, 255},
    {0x00, 0xe0, 0xb8, 255},
}};
constexpr float glowBlur = 10;
constexpr Color armorColor = {0xcb, 0xd5, 0xe1, 255};
constexpr int crackStages = 2;
}  // namespace bricks

constexpr int lives = 3;

namespace barrier {
constexpr float offset = 4;  // how far above the bottom edge it sits
constexpr Color color = {0x2d, 0xd4, 0xbf, 255};
constexpr double blinkMs = 2000;  // it blinks for this long before it runs out
}  // namespace barrier

enum class PowerUpKind { Expand, Slow, Shrink, Fast, Magnet, Reverse, Fireball, Barrier, ExtraLife };
constexpr int powerUpKindCount = 9;

namespace powerUps {
constexpr float dropChance = 0.2f;
constexpr float radius = 11;
constexpr float fallSpeed = 2;
constexpr float glowBlur = 12;

struct Type {
  PowerUpKind kind;
  float weight;       // rarity: common 4, uncommon 2.5, rare 1.5, epic 1
  Color color;
  double durationMs;  // how long a timed power-up lasts
};

constexpr float common = 4, uncommon = 2.5f, rare = 1.5f, epic = 1;
constexpr double defaultDurationMs = 5000;

constexpr std::array<Type, powerUpKindCount> types = {{
    {PowerUpKind::Expand, common, {0x4a, 0xde, 0x80, 255}, defaultDurationMs},
    {PowerUpKind::Slow, common, {0x38, 0xbd, 0xf8, 255}, defaultDurationMs},
    {PowerUpKind::Shrink, common, {0xfb, 0x71, 0x85, 255}, defaultDurationMs},
    {PowerUpKind::Fast, common, {0xc0, 0x84, 0xfc, 255}, defaultDurationMs},
    {PowerUpKind::Magnet, uncommon, {0xfa, 0xcc, 0x15, 255}, 8000},
    {PowerUpKind::Reverse, uncommon, {0xef, 0x44, 0x44, 255}, defaultDurationMs},
    {PowerUpKind::Fireball, uncommon, {0xfb, 0x92, 0x3c, 255}, defaultDurationMs},
    {PowerUpKind::Barrier, rare, {0x2d, 0xd4, 0xbf, 255}, 10000},
    {PowerUpKind::ExtraLife, epic, {0xf4, 0x72, 0xb6, 255}, 0},
}};

constexpr const Type& typeOf(PowerUpKind kind) { return types[static_cast<int>(kind)]; }
}  // namespace powerUps

namespace effects {
constexpr float expandScale = 1.5f;
constexpr float shrinkScale = 1 / 1.5f;
constexpr float fastScale = 1.5f;
constexpr float slowScale = 0.6f;
constexpr float magnetPull = 0.06f;
constexpr float magnetMaxSpeed = 4;
}  // namespace effects

namespace levels {
constexpr float speedIncrease = 0.08f;

struct LevelMap {
  std::string_view name;
  // '#' is a normal brick, a digit is an armored brick that takes that many
  // hits, anything else is empty.
  std::array<std::string_view, 10> rows;
  int rowCount;
};

constexpr std::array<LevelMap, 5> maps = {{
    {"Wall",
     {"############", "############", "############", "############", "############"},
     5},
    {"Pyramid",
     {".......33.......", "......3333......", ".....######.....", "....########....",
      "...##########...", "..############..", ".##############.", "################"},
     8},
    {"Diamond",
     {".......3333.......", "......######......", ".....########.....", "....##########....",
      "..#####3..3#####..", "....##########....", ".....########.....", "......######......",
      ".......3333......."},
     9},
    {"Checker",
     {"##..##..##..##..##", "##..##..##..##..##", "..##..33..##..33..", "..##..33..##..33..",
      "##..##..##..##..##", "##..##..##..##..##", "..##..##..##..##..", "..##..##..##..##.."},
     8},
    {"Invader",
     {"33333333333333333", ".#.#.#.#.#.#.#.#.", ".....#.....#.....", "......#...#......",
      ".....#######.....", "....##.###.##....", "...###########...", "...#.#######.#...",
      "...#.#.....#.#...", "......##.##......"},
     10},
}};
}  // namespace levels

// The game runs in fixed 60 Hz ticks, like the browser version.
constexpr double stepSeconds = 1.0 / 60.0;

}  // namespace config

using config::PowerUpKind;
