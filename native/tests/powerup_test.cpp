// Power-up rules, ported from ../tests/gameplay.test.js.
#include <doctest/doctest.h>

#include <cmath>

#include "collision.h"
#include "game.h"

namespace {

using namespace config;
using K = PowerUpKind;

// A game with the ball launched and one tick played.
Game launched() {
  Game game;
  game.dropChance = 0;
  PointerInput input;
  game.update(input, true);
  game.update(input, false);
  return game;
}

PowerUp powerUpAt(float x, float y, K kind = K::Expand) {
  PowerUp p;
  p.x = x;
  p.y = y;
  p.kind = kind;
  return p;
}

}  // namespace

TEST_CASE("timed power-ups expire on their own and never stack") {
  Game game = launched();
  game.collectPowerUp(K::Expand, 0);
  game.collectPowerUp(K::Expand, 100);
  game.collectPowerUp(K::Slow, 0);
  game.applyEffects(1000);
  CHECK(game.paddle.width == paddle::width * effects::expandScale);
  CHECK(game.balls.front().speedScale == effects::slowScale);

  game.applyEffects(100 + powerUps::defaultDurationMs);
  CHECK(game.paddle.width == paddle::width);
  CHECK(game.balls.front().speedScale == 1);
}

TEST_CASE("losing a life clears active effects and falling power-ups") {
  Game game = launched();
  PointerInput input;
  game.collectPowerUp(K::Fast, game.nowMs());
  game.powerUps.push_back(powerUpAt(0, 0));
  game.balls.front().y = view::height + 100;
  game.update(input, false);

  CHECK(game.lives == config::lives - 1);
  CHECK(game.state == GameState::Ready);
  CHECK(game.powerUps.empty());
  game.applyEffects(game.nowMs());
  CHECK(game.balls.front().speedScale == 1);
}

TEST_CASE("power-ups multiply the base ball speed") {
  Game game = launched();
  const float base = std::hypot(ball::speed, ball::speed);
  CHECK(game.balls.front().distancePerTick() == doctest::Approx(base));

  game.collectPowerUp(K::Fast, 0);
  game.applyEffects(1);
  CHECK(game.balls.front().distancePerTick() == doctest::Approx(base * effects::fastScale));

  game.effectsUntil.fill(0);
  game.collectPowerUp(K::Slow, 0);
  game.applyEffects(1);
  CHECK(game.balls.front().distancePerTick() == doctest::Approx(base * effects::slowScale));
}

TEST_CASE("an armored brick drops a power-up only when it breaks, and every hit scores") {
  Game game = launched();
  game.dropChance = 1;
  static constexpr levels::LevelMap one = {"one", {"3"}, 1};
  Bricks grid(one);
  Brick& armored = *grid.grid[0][0];
  const int scoreBefore = game.score;

  for (int hit = 1; hit <= 3; ++hit) {
    const int damage = armored.hit(1);
    game.handleBrickHits({{&armored, damage, !armored.alive}});
    if (hit < 3) CHECK(game.powerUps.empty());
  }
  CHECK_FALSE(armored.alive);
  CHECK(game.score - scoreBefore == 3 * bricks::points);
  CHECK(game.powerUps.size() == 1);
}

TEST_CASE("a fireball breaks an armored brick in one hit and flies on through") {
  static constexpr levels::LevelMap one = {"one", {"3"}, 1};
  Bricks grid(one);
  Brick& armored = *grid.grid[0][0];
  Ball b;
  b.x = armored.x + armored.width / 2;
  b.y = armored.y + armored.height / 2;
  b.dx = 0;
  b.dy = -5;
  b.fireball = true;

  const auto hits = collision::ballBricks(b, grid);
  REQUIRE(hits.size() == 1);
  CHECK(hits[0].damage == 3);
  CHECK(hits[0].destroyed);
  CHECK(b.dy == -5);  // no bounce
}

TEST_CASE("the barrier bounces a falling ball for ten seconds, then disappears") {
  Game game = launched();
  PointerInput input;
  const auto drop = [&] {
    Ball& b = game.balls.front();
    b.x = 5, b.y = view::height - 30, b.dx = 0, b.dy = 20;
  };

  game.collectPowerUp(K::Barrier, game.nowMs());
  drop();
  game.update(input, false);
  CHECK(game.balls.front().dy < 0);
  CHECK(game.balls.front().y + game.balls.front().radius <= game.barrierY());
  CHECK(game.lives == config::lives);

  // jump past the end of the barrier
  game.effectsUntil[static_cast<int>(K::Barrier)] = game.nowMs();
  drop();
  for (int i = 0; i < 5; ++i) game.update(input, false);
  CHECK(game.lives == config::lives - 1);
}

TEST_CASE("stronger power-ups are rarer") {
  float total = 0;
  for (const auto& t : powerUps::types) total += t.weight;
  const auto odds = [&](K k) { return powerUps::typeOf(k).weight / total; };

  CHECK(powerUps::common > powerUps::uncommon);
  CHECK(powerUps::uncommon > powerUps::rare);
  CHECK(powerUps::rare > powerUps::epic);
  CHECK(powerUps::typeOf(K::ExtraLife).weight == powerUps::epic);
  CHECK(powerUps::typeOf(K::Barrier).weight == powerUps::rare);
  CHECK(odds(K::ExtraLife) < 0.05f);

  CHECK(PowerUp::pickType(0) == powerUps::types.front().kind);
  CHECK(PowerUp::pickType(0.9999f) == powerUps::types.back().kind);
}

TEST_CASE("every type's table entry matches its kind") {
  for (int i = 0; i < powerUpKindCount; ++i) CHECK(static_cast<int>(powerUps::types[i].kind) == i);
}

TEST_CASE("the magnet pulls falling power-ups toward the paddle") {
  Game game = launched();
  const auto paddleCenter = [&] { return game.paddle.x + game.paddle.width / 2; };

  game.powerUps = {powerUpAt(paddleCenter() - 300, 50)};
  game.updatePowerUps(0);
  CHECK(game.powerUps[0].x == paddleCenter() - 300);

  game.collectPowerUp(K::Magnet, 0);
  game.applyEffects(1);
  game.powerUps = {powerUpAt(paddleCenter() - 300, 50)};
  game.updatePowerUps(1);
  const float step = game.powerUps[0].x - (paddleCenter() - 300);
  CHECK(step > 0);
  CHECK(step <= effects::magnetMaxSpeed);
}

TEST_CASE("reverse controls mirror the paddle") {
  Game game = launched();
  PointerInput input;
  input.mouseX = 100;
  game.update(input, false);
  game.collectPowerUp(K::Reverse, game.nowMs());
  game.update(input, false);
  CHECK(game.paddle.reversed);
  CHECK(game.paddle.x + game.paddle.width / 2 == doctest::Approx(view::width - 100));

  game.effectsUntil[static_cast<int>(K::Reverse)] = game.nowMs();
  game.update(input, false);
  CHECK_FALSE(game.paddle.reversed);
}

TEST_CASE("catching a power-up with the paddle collects it") {
  Game game = launched();
  game.powerUps = {powerUpAt(game.paddle.x + game.paddle.width / 2, game.paddle.y() - 5, K::ExtraLife)};
  const int lives = game.lives;
  game.updatePowerUps(game.nowMs());
  CHECK(game.powerUps.empty());
  CHECK(game.lives == lives + 1);
}
