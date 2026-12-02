#pragma once

#include "raylib.h"

// Mirrors CONFIG in src/config.ts. Values are in game units; the play field is
// always 800x960 and gets scaled to fit the window.
namespace config {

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

namespace spin {
// Paddle speed is averaged over this many ticks (about 83 ms).
constexpr int paddleWindow = 5;
}  // namespace spin

// The game runs in fixed 60 Hz ticks, like the browser version.
constexpr double stepSeconds = 1.0 / 60.0;

}  // namespace config
