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
constexpr float glowBlur = 14;
}  // namespace ball

namespace spin {
// Paddle speed is averaged over this many ticks (about 83 ms).
constexpr int paddleWindow = 5;
// When a ball has no spin, at least this much of its speed is kept vertical,
// so it can't bounce sideways between the walls forever.
constexpr float minVerticalRatio = 0.38f;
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
