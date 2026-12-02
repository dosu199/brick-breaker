// The Box2D brick debris. It has no browser version: these check it behaves
// and tidies up after itself.
#include <doctest/doctest.h>

#include "debris.h"
#include "game.h"

namespace {
const Rectangle offscreenPaddle = {0, config::view::height + 500, 100, 12};
}

TEST_CASE("a broken brick shatters into a few shards that fall out of the field") {
  Debris debris;
  debris.shatter({300, 100, 60, 20}, RED);
  CHECK(debris.size() == static_cast<size_t>(config::debris::shardsPerBrick));

  for (int i = 0; i < config::debris::lifeTicks + 1; ++i) debris.update(offscreenPaddle);
  CHECK(debris.size() == 0);
}

TEST_CASE("the number of shards is capped, oldest first") {
  Debris debris;
  for (int i = 0; i < 200; ++i) debris.shatter({300, 100, 60, 20}, RED);
  CHECK(debris.size() == config::debris::maxShards);
}

TEST_CASE("shards land on the paddle instead of falling through it") {
  Debris debris;
  const Rectangle paddle = {250, 800, 300, 12};
  debris.shatter({370, 700, 60, 20}, RED);
  for (int i = 0; i < 60; ++i) debris.update(paddle);
  CHECK(debris.size() > 0);  // still resting on the paddle after a second
}

TEST_CASE("the game reports the bricks it breaks, once") {
  Game game;
  game.dropChance = 0;
  Brick& brick = *game.bricks.grid[0][0];
  brick.hit(brick.hitsLeft);
  game.handleBrickHits({{&brick, 1, true}});
  REQUIRE(game.broken.size() == 1);
  CHECK(game.broken[0].box.x == brick.x);

  PointerInput input;
  game.update(input, false);
  CHECK(game.broken.empty());
}
