// Relic and combo rules, ported from ../tests/relics.test.js.
#include <doctest/doctest.h>

#include <algorithm>
#include <cmath>
#include <set>

#include "collision.h"
#include "game.h"

namespace {

using namespace config;

constexpr int ticksPerSecond = 60;
const int pickDelayTicks = static_cast<int>(std::ceil(relics::pickDelayMs * ticksPerSecond / 1000));

// Launches, then breaks every brick, which opens the upgrade screen.
void clearLevel(Game& game) {
  PointerInput input;
  game.update(input, true);
  for (auto& row : game.bricks.grid) {
    for (auto& cell : row) {
      if (cell) cell->alive = false;
    }
  }
  game.update(input, false);
}

// Waits out the pick delay with no input.
void waitForPick(Game& game, PointerInput& input) {
  for (int i = 0; i < pickDelayTicks; ++i) game.update(input, false);
}

void giveRelic(Game& game, RelicId id, int times = 1) {
  for (int i = 0; i < times; ++i) game.relics.add(id);
}

Brick* firstBrick(Game& game) {
  for (auto& row : game.bricks.grid) {
    for (auto& cell : row) {
      if (cell && cell->alive) return &*cell;
    }
  }
  return nullptr;
}

std::vector<Brick*> allBricks(Game& game) {
  std::vector<Brick*> out;
  for (auto& row : game.bricks.grid) {
    for (auto& cell : row) {
      if (cell) out.push_back(&*cell);
    }
  }
  return out;
}

void breakBrick(Game& game, Brick& brick, const Ball* ball = nullptr) {
  brick.hit(brick.hitsLeft);
  game.handleBrickHits({{&brick, 1, true}}, ball);
}

// A brick grid holding a single brick at (100, 100), 60x20, with `hits` hit points.
Bricks loneBrick(int hits = 1) {
  Bricks bricks(levels::maps[0]);
  for (auto& row : bricks.grid) {
    for (auto& cell : row) cell->alive = false;
  }
  Brick& brick = *bricks.grid[0][0];
  brick = Brick();
  brick.x = 100;
  brick.y = 100;
  brick.width = 60;
  brick.height = 20;
  brick.maxHits = brick.hitsLeft = hits;
  return bricks;
}

float randomFrom(std::mt19937& rng) { return std::uniform_real_distribution<float>(0, 1)(rng); }

}  // namespace

TEST_CASE("offers are distinct and never include a maxed-out relic") {
  Relics r;
  for (int i = 0; i < 3; ++i) r.add(RelicId::Wide);
  std::mt19937 rng(1);
  for (int i = 0; i < 50; ++i) {
    const auto offered = r.offer(relics::choices, [&] { return randomFrom(rng); });
    REQUIRE(offered.size() == static_cast<size_t>(relics::choices));
    std::set<RelicId> ids;
    for (const Relic* relic : offered) ids.insert(relic->id);
    CHECK(ids.size() == offered.size());
    CHECK(ids.count(RelicId::Wide) == 0);
  }
}

TEST_CASE("a relic bonus is its value times how many are owned") {
  Relics r;
  CHECK(r.bonus(RelicId::Greed) == 0);
  r.add(RelicId::Greed);
  r.add(RelicId::Greed);
  CHECK(r.bonus(RelicId::Greed) == doctest::Approx(1.0));
}

TEST_CASE("offers are drawn by rarity weight") {
  // Only Glass Cannon (legendary, weight 1) and Wide Paddle (common, weight 6) left.
  Relics r;
  for (const Relic& relic : relics::pool) {
    if (relic.id != RelicId::GlassCannon && relic.id != RelicId::Wide) {
      for (int i = 0; i < std::min(relic.maxStacks, 5); ++i) r.add(relic.id);
    }
  }
  r.owned[static_cast<int>(RelicId::SpareHeart)] = relics::unlimited;
  // Wide comes first in the pool: a roll in the first 6/7 picks it.
  CHECK(r.offer(1, [] { return 0.8f; })[0]->id == RelicId::Wide);
  CHECK(r.offer(1, [] { return 0.9f; })[0]->id == RelicId::GlassCannon);
  CHECK(r.offer(5, [] { return 0.5f; }).size() == 2);
}

TEST_CASE("Glass Cannon blocks Spare Heart from being offered") {
  Relics r;
  r.add(RelicId::GlassCannon);
  std::mt19937 rng(2);
  for (int i = 0; i < 50; ++i) {
    for (const Relic* relic : r.offer(relics::choices, [&] { return randomFrom(rng); })) {
      CHECK(relic->id != RelicId::SpareHeart);
    }
  }
}

TEST_CASE("clearing a level shows upgrade cards instead of starting the next level") {
  Game game;
  clearLevel(game);
  CHECK(game.state == GameState::Upgrade);
  CHECK(game.level == 0);
  CHECK(game.offers.size() == static_cast<size_t>(relics::choices));
}

TEST_CASE("a click right as the level clears is ignored, so a card is not picked by accident") {
  Game game;
  clearLevel(game);
  PointerInput input;
  for (int i = 0; i < pickDelayTicks - 2; ++i) game.update(input, true);
  CHECK(game.state == GameState::Upgrade);
  CHECK(game.relics.list().empty());
}

TEST_CASE("clicking picks the card under the mouse") {
  Game game;
  clearLevel(game);
  const RelicId third = game.offers[2]->id;
  const Rectangle box = game.cardLayout().cards[2].box;
  PointerInput input;
  input.mouseX = box.x + box.width / 2;
  waitForPick(game, input);

  game.update(input, true);

  CHECK(game.level == 1);
  CHECK(game.state == GameState::Ready);
  CHECK(game.relics.stacks(third) == 1);
}

TEST_CASE("number keys pick a card directly") {
  Game game;
  clearLevel(game);
  const RelicId second = game.offers[1]->id;
  PointerInput input;
  input.mouseX = 0;
  waitForPick(game, input);

  game.update(input, false, 1);

  CHECK(game.relics.stacks(second) == 1);
  CHECK(game.level == 1);
}

TEST_CASE("a new run starts without relics") {
  Game game;
  giveRelic(game, RelicId::Greed);
  game.state = GameState::Lost;
  PointerInput input;
  game.update(input, true);
  CHECK(game.relics.stacks(RelicId::Greed) == 0);
}

TEST_CASE("Spare Heart adds a life when picked") {
  Game game;
  clearLevel(game);
  game.offers = {&relics::get(RelicId::SpareHeart)};
  game.pickRelic(0);
  CHECK(game.lives == config::lives + 1);
}

TEST_CASE("Wide Paddle stacks with the expand power-up") {
  Game game;
  giveRelic(game, RelicId::Wide, 2);
  game.applyEffects(0);
  CHECK(game.paddle.width == doctest::Approx(paddle::width * 1.4));

  game.collectPowerUp(PowerUpKind::Expand, 0);
  game.applyEffects(1);
  CHECK(game.paddle.width == doctest::Approx(paddle::width * 1.4 * effects::expandScale));
}

TEST_CASE("Heavy Ball breaks a 3-hit armored brick in two hits") {
  Game game;
  giveRelic(game, RelicId::Heavy);
  game.applyEffects(0);
  Bricks bricks = loneBrick(3);
  Brick& brick = *bricks.grid[0][0];
  Ball& ball = game.balls.front();
  auto hitFromBelow = [&] {
    ball.x = 130;
    ball.y = 125;
    ball.dx = 0;
    ball.dy = -5;
    return collision::ballBricks(ball, bricks).at(0);
  };

  CHECK(ball.damage == 2);
  CHECK(hitFromBelow().damage == 2);
  CHECK(hitFromBelow().damage == 1);  // capped at what the brick has left
  CHECK_FALSE(brick.alive);
}

TEST_CASE("Greed multiplies points, Lucky raises the drop chance") {
  Game game;
  game.dropChance = 0;
  giveRelic(game, RelicId::Greed);
  game.handleBrickHits({{firstBrick(game), 1, false}});
  CHECK(game.score == bricks::points * 3 / 2);

  giveRelic(game, RelicId::Lucky, 3);
  CHECK(game.relics.bonus(RelicId::Lucky) == doctest::Approx(0.18));
}

TEST_CASE("Long Fuse makes timed power-ups last longer") {
  Game game;
  giveRelic(game, RelicId::LongFuse);
  game.collectPowerUp(PowerUpKind::Slow, 0);
  game.applyEffects(powerUps::defaultDurationMs + 1);
  CHECK(game.balls.front().speedScale == effects::slowScale);  // still slow after the normal duration
}

TEST_CASE("Steady Hand slows the ball for the rest of the run") {
  Game game;
  giveRelic(game, RelicId::Steady);
  game.startLevel(0);
  CHECK(game.balls.front().speed == doctest::Approx(ball::speed * 0.92));
}

TEST_CASE("Safety Net raises a barrier on every launch") {
  Game game;
  giveRelic(game, RelicId::SafetyNet);
  PointerInput input;
  game.update(input, true);
  CHECK(game.state == GameState::Playing);
  CHECK(game.barrierRemaining == doctest::Approx(6000));
}

TEST_CASE("Glass Cannon drops you to one life, keeps you there, and doubles damage and points") {
  Game game;
  game.dropChance = 0;
  clearLevel(game);
  game.offers = {&relics::get(RelicId::GlassCannon)};
  game.pickRelic(0);

  CHECK(game.lives == 1);
  game.collectPowerUp(PowerUpKind::ExtraLife, 0);
  CHECK(game.lives == 1);  // extra lives are wasted

  game.applyEffects(0);
  CHECK(game.balls.front().damage == 2);
  game.handleBrickHits({{firstBrick(game), 1, false}});
  CHECK(game.score == bricks::points * 2);
}

TEST_CASE("Echo doubles power-up durations and extra lives") {
  Game game;
  giveRelic(game, RelicId::Echo);
  game.collectPowerUp(PowerUpKind::ExtraLife, 0);
  CHECK(game.lives == config::lives + 2);

  game.collectPowerUp(PowerUpKind::Slow, 0);
  game.applyEffects(powerUps::defaultDurationMs * 2 - 1);
  CHECK(game.balls.front().speedScale == effects::slowScale);
}

TEST_CASE("Volatile explosions chain through neighbouring bricks") {
  Game game;
  game.fixedRandom = [] { return 0.0f; };  // every roll succeeds
  game.dropChance = -1;                     // except drops: no power-ups, even with the roll at 0
  giveRelic(game, RelicId::Volatile);

  breakBrick(game, *firstBrick(game));

  CHECK(game.bricks.remaining() == 0);  // every roll explodes, so the whole wall goes
  CHECK(game.combo > 1);                // explosion hits count toward the combo
}

TEST_CASE("without Volatile a broken brick does not hurt its neighbours") {
  Game game;
  game.fixedRandom = [] { return 0.0f; };
  game.dropChance = -1;
  const int total = game.bricks.remaining();
  breakBrick(game, *firstBrick(game));
  CHECK(game.bricks.remaining() == total - 1);
}

TEST_CASE("Splitter splits the ball every 12 broken bricks, every 6 with two copies") {
  Game game;
  game.dropChance = 0;
  const std::vector<Brick*> bricks = allBricks(game);
  giveRelic(game, RelicId::Splitter);

  for (int i = 0; i < relics::splitEvery - 1; ++i) breakBrick(game, *bricks[i]);
  CHECK(game.balls.size() == 1);
  breakBrick(game, *bricks[relics::splitEvery - 1]);
  CHECK(game.balls.size() == 2);

  giveRelic(game, RelicId::Splitter);
  for (int i = 20; i < 26; ++i) breakBrick(game, *bricks[i]);
  CHECK(game.balls.size() == 3);
}

TEST_CASE("a split ball heads off at an angle, never flatter than the original") {
  Ball ball;
  ball.x = 100;
  ball.y = 100;
  ball.dx = 5;
  ball.dy = -5;
  const Ball copy = ball.split(0.35f);
  CHECK(std::hypot(copy.dx, copy.dy) == doctest::Approx(std::hypot(5.0, 5.0)));
  CHECK(std::abs(copy.dy) > std::abs(ball.dy));
  CHECK(copy.x == 100);
  CHECK(copy.y == 100);
}

TEST_CASE("losing one of several balls does not cost a life") {
  Game game;
  PointerInput input;
  game.update(input, true);
  game.balls.push_back(game.balls.front().split(0.35f));
  game.balls[0].y = view::height + 100;
  game.update(input, false);

  CHECK(game.balls.size() == 1);
  CHECK(game.lives == config::lives);
  CHECK(game.state == GameState::Playing);
}

TEST_CASE("a split during a tick doesn't break the ball loop") {
  // Splitter adds balls while they move, which must not upset the moving ball.
  Game game;
  game.dropChance = 0;
  giveRelic(game, RelicId::Splitter, 2);
  PointerInput input;
  game.update(input, true);
  for (int i = 0; i < 60 * 60 && game.state == GameState::Playing; ++i) {
    input.mouseX = game.balls.front().x;
    game.update(input, false);
  }
  CHECK(game.balls.size() <= static_cast<size_t>(relics::maxBalls));
  CHECK(game.score > 0);
}

TEST_CASE("Ricochet: wall bounces charge the ball, and a charged ball smashes through a brick") {
  Ball ball;
  ball.maxCharges = 2;
  for (int i = 0; i < 3; ++i) {
    ball.x = view::width - 1;
    ball.y = 200;
    ball.dx = 5;
    ball.dy = -5;
    ball.update();
  }
  CHECK(ball.charges == 2);  // capped

  Bricks bricks = loneBrick();
  Brick& brick = *bricks.grid[0][0];
  ball.x = 130;
  ball.y = 125;
  ball.dx = 0;
  ball.dy = -5;
  collision::ballBricks(ball, bricks);

  CHECK_FALSE(brick.alive);
  CHECK(ball.dy == -5);  // no bounce
  CHECK(ball.charges == 1);
}

TEST_CASE("the combo multiplier grows with hits and resets when the ball touches the paddle") {
  Game game;
  game.dropChance = 0;
  PointerInput input;
  game.update(input, true);
  Brick* brick = firstBrick(game);

  for (int i = 0; i < combo::hitsPerStep; ++i) game.handleBrickHits({{brick, 1, false}});
  CHECK(game.comboMultiplier() == 1 + combo::stepBonus);
  CHECK(Game::comboMultiplier(1000) == combo::maxMultiplier);  // capped

  const int before = game.score;
  game.handleBrickHits({{brick, 1, false}});
  CHECK(game.score - before == static_cast<int>(bricks::points * (1 + combo::stepBonus)));

  Ball& ball = game.balls.front();
  ball.x = game.paddle.x + game.paddle.width / 2;
  ball.y = game.paddle.y() - ball.radius - 1;
  ball.dx = 0;
  ball.dy = 3;
  game.update(input, false);
  CHECK(game.combo == 0);
  CHECK(game.bestCombo == combo::hitsPerStep + 1);
}

TEST_CASE("breaking a brick bursts particles, and a new level clears them") {
  Game game;
  game.dropChance = 0;
  breakBrick(game, *firstBrick(game));
  CHECK(game.particles.sparks.size() == static_cast<size_t>(particles::count));
  CHECK(game.particles.rings.size() == 1);
  game.startLevel(1);
  CHECK(game.particles.sparks.empty());
}

TEST_CASE("a partial hit chips a few sparks without the shockwave ring") {
  Particles p;
  p.burst(0, 0, 50, 20, RED, 0.35f);
  CHECK(p.sparks.size() == static_cast<size_t>(std::lround(particles::count * 0.35f)));
  CHECK(p.rings.empty());
}

TEST_CASE("sparks fly, fall under gravity and disappear when their life runs out") {
  Particles p;
  p.burst(100, 100, 10, 10, RED);
  const float y0 = p.sparks[0].y;
  const float dy0 = p.sparks[0].dy;
  p.update();
  CHECK(p.sparks[0].dy == doctest::Approx(dy0 * particles::drag + particles::gravity));
  CHECK(p.sparks[0].y != y0);
  for (int i = 0; i < particles::life; ++i) p.update();
  CHECK(p.sparks.empty());
  CHECK(p.rings.empty());
}

TEST_CASE("the number of sparks is capped so big chains stay smooth") {
  Particles p;
  for (int i = 0; i < 100; ++i) p.burst(0, 0, 10, 10, RED);
  CHECK(p.sparks.size() == particles::max);
}

TEST_CASE("the starfield keeps its density and recycles stars at the top") {
  Starfield s;
  CHECK(s.stars.size() == static_cast<size_t>(std::lround(view::width * view::height * stars::density)));
  s.stars[0].y = view::height + 1;
  s.update();
  CHECK(s.stars[0].y == 0);
}
