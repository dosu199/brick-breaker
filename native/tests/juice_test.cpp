// The effects with no browser version (config::juice): the level intro, the
// combo break, the game-over collapse and screen shake.
#include <doctest/doctest.h>

#include "debris.h"
#include "game.h"

namespace {

using namespace config;

template <typename F>
void forEachBrick(Game& game, F f) {
  for (auto& row : game.bricks.grid) {
    for (auto& cell : row) {
      if (cell) f(*cell);
    }
  }
}

// Runs ticks until `done` or the limit; returns the ticks it took.
template <typename F>
int runUntil(Game& game, PointerInput& input, F done, int limit = 60 * 10) {
  int ticks = 0;
  while (!done() && ticks < limit) {
    game.update(input, false);
    ++ticks;
  }
  return ticks;
}

// Hits the first brick `hits` times without breaking it.
void buildCombo(Game& game, int hits) {
  Brick* brick = nullptr;
  forEachBrick(game, [&](Brick& b) {
    if (!brick) brick = &b;
  });
  for (int i = 0; i < hits; ++i) game.handleBrickHits({{brick, 1, false}});
}

// Puts the ball just above the paddle, falling, so the next tick bounces it.
void dropOnPaddle(Game& game) {
  Ball& ball = game.balls.front();
  ball.x = game.paddle.x + game.paddle.width / 2;
  ball.y = game.paddle.y() - ball.radius - 1;
  ball.dx = 0;
  ball.dy = 3;
}

}  // namespace

TEST_CASE("a level starts with its bricks above the field, and they drop into place") {
  Game game;
  CHECK(game.introRunning);
  bool allAbove = true;
  forEachBrick(game, [&](const Brick& b) { allAbove = allAbove && b.y + b.dropY + b.height < 0; });
  CHECK(allAbove);

  PointerInput input;
  bool bounced = false;
  const int ticks = runUntil(game, input, [&] {
    forEachBrick(game, [&](const Brick& b) { bounced = bounced || b.dropSpeed < 0; });
    return !game.introRunning;
  });
  CHECK(bounced);           // they bounce when they land
  CHECK(ticks < 60 * 3);    // and it's over in a couple of seconds
  forEachBrick(game, [&](const Brick& b) {
    CHECK(b.dropY == 0);
    CHECK(b.landed);
  });
  CHECK(game.state == GameState::Ready);  // the intro never launches the ball
}

TEST_CASE("launching skips the rest of the intro") {
  Game game;
  PointerInput input;
  game.update(input, false);
  game.update(input, true);
  CHECK(game.state == GameState::Playing);
  CHECK_FALSE(game.introRunning);
  forEachBrick(game, [&](const Brick& b) { CHECK(b.dropY == 0); });
}

TEST_CASE("every new level drops in again") {
  Game game;
  PointerInput input;
  game.update(input, true);
  game.startLevel(1);
  CHECK(game.introRunning);
}

TEST_CASE("a combo with a multiplier cracks into pieces when the ball touches the paddle") {
  Game game;
  game.dropChance = 0;
  PointerInput input;
  game.update(input, true);
  buildCombo(game, combo::hitsPerStep);  // x1.5

  dropOnPaddle(game);
  game.update(input, false);

  CHECK(game.combo == 0);
  REQUIRE(game.comboBreak.has_value());
  CHECK(game.comboBreak->label == "×1.5");
  CHECK(game.comboBreak->pieces.size() == static_cast<size_t>(juice::comboBreak::cols * juice::comboBreak::rows));

  // The pieces fall, and are gone after a second.
  const float y0 = game.comboBreak->pieces[0].y;
  for (int i = 0; i < 20; ++i) game.update(input, false);
  if (game.comboBreak) CHECK(game.comboBreak->pieces[0].y > y0);
  for (int i = 0; i < juice::comboBreak::ticks; ++i) game.update(input, false);
  CHECK_FALSE(game.comboBreak.has_value());
}

TEST_CASE("a combo still at x1 just resets, with nothing to crack") {
  Game game;
  game.dropChance = 0;
  PointerInput input;
  game.update(input, true);
  buildCombo(game, combo::hitsPerStep - 1);
  dropOnPaddle(game);
  game.update(input, false);
  CHECK(game.combo == 0);
  CHECK_FALSE(game.comboBreak.has_value());
}

TEST_CASE("losing a life breaks the combo too") {
  Game game;
  game.dropChance = 0;
  PointerInput input;
  game.update(input, true);
  buildCombo(game, combo::hitsPerStep * 2);
  game.balls.front().y = view::height + 100;
  game.update(input, false);
  CHECK(game.comboBreak.has_value());
}

TEST_CASE("at game over every brick left is handed over to collapse") {
  Game game;
  PointerInput input;
  game.update(input, true);
  game.lives = 1;
  const int left = game.bricks.remaining();
  game.balls.front().y = view::height + 100;
  game.update(input, false);

  CHECK(game.state == GameState::Lost);
  CHECK(game.collapsed.size() == static_cast<size_t>(left));
  CHECK(game.bricks.remaining() == 0);  // they fall as debris now, not as bricks
  CHECK(game.shake > 0.5f);

  game.update(input, false);
  CHECK(game.collapsed.empty());  // handed over once
}

TEST_CASE("collapsing bricks hang a moment, let go bottom first, and are cleared away") {
  Debris debris;
  // Two rows: the bottom one should let go first.
  std::vector<Debris::Piece> wall;
  for (int c = 0; c < 6; ++c) {
    wall.push_back({{100.0f + c * 70, 100, 60, 20}, RED, false});
    wall.push_back({{100.0f + c * 70, 300, 60, 20}, BLUE, c == 0});
  }
  const Rectangle paddle = {350, 900, 100, 12};
  debris.collapse(wall);
  CHECK(debris.size() == wall.size());
  CHECK(debris.released() == 0);

  for (int i = 0; i < 10; ++i) debris.update(paddle);
  CHECK(debris.released() > 0);
  CHECK(debris.released() < static_cast<int>(wall.size()));

  // They land on the floor and pile up instead of falling out...
  CHECK(debris.hasFloor());
  for (int i = 10; i < juice::collapse::floorTicks - 5; ++i) debris.update(paddle);
  CHECK(debris.size() == wall.size());
  // ...until the floor gives way and the pile spills out of the field.
  for (int i = 0; i < 10; ++i) debris.update(paddle);
  CHECK_FALSE(debris.hasFloor());
  for (int i = 0; i < juice::collapse::lifeTicks; ++i) debris.update(paddle);
  CHECK(debris.size() == 0);
}

TEST_CASE("screen shake builds up, is capped and wears off") {
  Game game;
  CHECK(game.shakeOffset().x == 0);
  CHECK(game.shakeOffset().y == 0);

  game.addShake(0.7f);
  game.addShake(0.7f);
  CHECK(game.shake == 1);  // capped

  PointerInput input;
  game.update(input, false);
  const Vector2 offset = game.shakeOffset();
  CHECK(std::abs(offset.x) <= juice::shake::maxOffset);
  CHECK(std::abs(offset.y) <= juice::shake::maxOffset);

  for (int i = 0; i < 60; ++i) game.update(input, false);
  CHECK(game.shake == 0);
}

TEST_CASE("a spin blast shakes the screen more the stronger the spin") {
  Game weak, strong;
  PointerInput input;
  for (Game* g : {&weak, &strong}) g->update(input, true);
  Brick* target = nullptr;
  forEachBrick(weak, [&](Brick& b) {
    if (!target) target = &b;
  });
  Ball ball = weak.balls.front();
  ball.x = target->x;
  ball.y = target->y;
  BrickHit hit{target, 1, false};
  weak.spinBlast(ball, {hit}, 0.3f);
  Brick* strongTarget = &*strong.bricks.grid[target->row][target->col];
  strong.spinBlast(ball, {{strongTarget, 1, false}}, 1.0f);
  CHECK(weak.shake > 0);
  CHECK(strong.shake > weak.shake);
}
