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
constexpr Color chargeColor = {0xfd, 0xe0, 0x47, 255};  // Ricochet charge rings
constexpr float glowBlur = 14;
constexpr float fireballSpriteScale = 3;  // the comet sprite is 3x the ball, tail included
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

// Consecutive brick hits without touching the paddle build a score multiplier.
namespace combo {
constexpr int hitsPerStep = 5;
constexpr float stepBonus = 0.5f;
constexpr float maxMultiplier = 4;
constexpr double popMs = 250;
constexpr Color color = {0xfd, 0xe0, 0x47, 255};
}  // namespace combo

// Run-long upgrades. After every cleared level but the last the player picks
// one of `choices` random relics; owning a relic n times applies `value` n times.
enum class RelicId { Wide, Lucky, Heavy, SafetyNet, LongFuse, Greed, Steady, SpareHeart,
                     Volatile, Splitter, Ricochet, Echo, GlassCannon, None };
constexpr int relicCount = static_cast<int>(RelicId::None);
enum class Rarity { Common, Rare, Legendary };

namespace relics {
constexpr int choices = 3;
constexpr double pickDelayMs = 500;
namespace card {
constexpr float width = 230, height = 270, gap = 32, sideMargin = 40;
}
struct RarityInfo {
  const char* name;
  float weight;  // offer weight
  Color color;
};
constexpr std::array<RarityInfo, 3> rarity = {{
    {"COMMON", 6, {0x94, 0xa3, 0xb8, 255}},
    {"RARE", 3, {0x38, 0xbd, 0xf8, 255}},
    {"LEGENDARY", 1, {0xfa, 0xcc, 0x15, 255}},
}};
constexpr int splitEvery = 12;
constexpr float splitAngle = 0.35f;
constexpr int maxBalls = 8;
constexpr Color explosionColor = {0xfb, 0x92, 0x3c, 255};
constexpr int unlimited = 1000000;  // maxStacks of a relic that can always be picked again

struct Relic {
  RelicId id;
  const char* name;
  const char* description;
  float value;
  int maxStacks;
  Color color;
  Rarity rarity = Rarity::Common;
  // Not offered while this relic is owned.
  RelicId conflicts = RelicId::None;
};

constexpr std::array<Relic, relicCount> pool = {{
    {RelicId::Wide, "Wide Paddle", "Paddle is 20% wider.", 0.2f, 3, {0x4a, 0xde, 0x80, 255}},
    {RelicId::Lucky, "Lucky Charm", "+6% chance that a broken brick drops a power-up.", 0.06f, 3, {0xfa, 0xcc, 0x15, 255}},
    {RelicId::Heavy, "Heavy Ball", "Every hit deals +1 damage to armored bricks.", 1, 2, {0xcb, 0xd5, 0xe1, 255}},
    {RelicId::SafetyNet, "Safety Net", "Every launch raises a barrier for 6 seconds.", 6000, 2, {0x2d, 0xd4, 0xbf, 255}},
    {RelicId::LongFuse, "Long Fuse", "Timed power-ups last 50% longer. Good and bad ones.", 0.5f, 2, {0xfb, 0x92, 0x3c, 255}},
    {RelicId::Greed, "Greed", "Bricks score 50% more points.", 0.5f, 3, {0xf4, 0x72, 0xb6, 255}},
    {RelicId::Steady, "Steady Hand", "The ball moves 8% slower.", 0.08f, 2, {0x38, 0xbd, 0xf8, 255}},
    {RelicId::SpareHeart, "Spare Heart", "Gain one life right now.", 1, unlimited, {0xff, 0x2e, 0x88, 255}},
    {RelicId::Volatile, "Volatile", "Broken bricks have a 20% chance to explode and hit every brick around them.", 0.2f, 2,
     {0xf9, 0x73, 0x16, 255}, Rarity::Rare},
    {RelicId::Splitter, "Splitter", "Every 12th brick you break splits a ball in two. A second copy halves the count.", 1, 2,
     {0xa7, 0x8b, 0xfa, 255}, Rarity::Rare},
    {RelicId::Ricochet, "Ricochet", "Wall bounces charge the ball (up to 2). A charged ball hits harder and smashes through.",
     2, 2, {0xfd, 0xe0, 0x47, 255}, Rarity::Rare},
    {RelicId::Echo, "Echo", "Power-ups count twice: double duration, two lives. Half as many drop.", 1, 1,
     {0x67, 0xe8, 0xf9, 255}, Rarity::Rare},
    {RelicId::GlassCannon, "Glass Cannon", "Double damage and double points. You drop to 1 life and can never hold more.", 1, 1,
     {0xf1, 0xf5, 0xf9, 255}, Rarity::Legendary, RelicId::SpareHeart},
}};

constexpr const Relic& get(RelicId id) { return pool[static_cast<int>(id)]; }
}  // namespace relics

// Sparks from broken bricks.
namespace particles {
constexpr int count = 24;
constexpr float speed = 4.2f;
constexpr float gravity = 0.14f;
constexpr float drag = 0.96f;
constexpr int life = 48;
constexpr float minSize = 2, maxSize = 4.5f;
constexpr float sparkChance = 0.25f;  // share of white sparks
constexpr size_t max = 600;
constexpr int ringLife = 14;
constexpr float ringScale = 0.55f;
}  // namespace particles

// Shards of broken bricks, simulated with Box2D (only for looks).
namespace debris {
constexpr int shardsPerBrick = 3;
constexpr size_t maxShards = 400;  // room for a whole level collapsing at game over
constexpr float gravity = 15;  // m/s², a bit more than Earth so it reads well
constexpr int lifeTicks = 150;  // shards that haven't fallen out fade away after this
constexpr int fadeTicks = 40;
}  // namespace debris

// Extra effects with no browser version: the level intro, the combo break,
// the game-over collapse and screen shake. None of them touch the rules.
namespace juice {
// Bricks drop in from above at the start of a level and bounce into place,
// bottom rows first. Launching skips the rest of it.
namespace intro {
constexpr float gravity = 0.9f;      // units per tick², like a heavy brick
constexpr float bounce = 0.3f;       // share of the speed kept by a bounce
constexpr float settleSpeed = 2.5f;  // slower landings stop instead of bouncing
constexpr int rowDelay = 5;          // ticks between rows
constexpr float colDelay = 0.8f;     // ticks per column away from the middle
constexpr float startGap = 60;       // how far above the field a brick starts
}  // namespace intro
// When the combo resets, its "×n" label cracks into pieces that fall.
namespace comboBreak {
constexpr int cols = 3, rows = 2;
constexpr int ticks = 60;
constexpr float gravity = 0.35f;
constexpr float labelSize = 34;  // the label's size on screen, as drawCombo draws it
}  // namespace comboBreak
// At game over every remaining brick drops, bottom rows first, onto the
// paddle and out of the field.
namespace collapse {
constexpr int releaseTicks = 45;  // from the first brick letting go to the last
// The wall lands on a floor at the bottom and piles up; this many ticks
// after the collapse starts the floor gives way and the pile spills out.
constexpr int floorTicks = 150;
constexpr int lifeTicks = 420;
constexpr int fadeTicks = 60;
}  // namespace collapse
// Screen shake: big events add "trauma" (0 to 1) that wears off; the field
// moves by up to maxOffset x trauma².
namespace shake {
constexpr float maxOffset = 14;
constexpr float decay = 0.03f;  // trauma lost per tick
constexpr float lifeLost = 0.55f;
constexpr float collapse = 0.8f;
constexpr float explosion = 0.12f;  // each Volatile explosion in a chain
constexpr float blastMin = 0.15f, blastMax = 0.45f;  // spin blast, by spin strength
}  // namespace shake
}  // namespace juice

// The slowly falling starfield behind the field.
namespace stars {
constexpr float density = 0.0004f;
constexpr float minSpeed = 0.04f, maxSpeed = 0.35f;
constexpr float twinkleSpeed = 0.03f;
}  // namespace stars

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
using config::Rarity;
using config::RelicId;
