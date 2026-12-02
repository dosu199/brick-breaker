// Spin rules, ported from ../tests/spin.test.js.
#include <doctest/doctest.h>

#include <algorithm>
#include <cmath>

#include "collision.h"
#include "game.h"

namespace {

using namespace config;

bool near(float a, float b, float eps = 1e-5f) { return std::abs(a - b) <= eps * std::max(1.0f, std::abs(b)); }

// A paddle at a fixed spot moving at `velocity`.
Paddle paddleAt(float x, float velocity) {
  Paddle p;
  p.x = x;
  p.velocity = velocity;
  return p;
}

// A ball just touching the top of the paddle, falling, at `offset` (-1 left edge, 1 right edge).
Ball ballOn(const Paddle& p, float offset = 0, float spin = 0) {
  Ball b;
  b.x = p.x + p.width / 2 * (1 + offset);
  b.y = p.y() - b.radius + 1;
  b.dx = 0;
  b.dy = 3;
  b.spin = spin;
  return b;
}

float heading(const Ball& b) { return std::atan2(b.dx, -b.dy); }

}  // namespace

TEST_CASE("a paddle hit spins the ball from the paddle speed, smoothly capped, replacing old spin") {
  const auto hitWith = [](float velocity, float oldSpin = 0) {
    const Paddle p = paddleAt(350, velocity);
    Ball b = ballOn(p, 0, oldSpin);
    REQUIRE(collision::ballPaddle(b, p));
    return b.spin;
  };

  CHECK(near(hitWith(10), -spin::max * std::tanh(10 / spin::fullSpeed)));
  CHECK(hitWith(4) < -0.3f * spin::max);  // even a gentle swipe gives a good share
  CHECK(hitWith(20) < hitWith(10));
  CHECK(hitWith(10) < hitWith(5));
  CHECK(hitWith(10) < 0);   // moving right spins it counter-clockwise
  CHECK(hitWith(-10) > 0);  // moving left spins it clockwise
  CHECK(near(hitWith(1000), -spin::max));
  CHECK(near(hitWith(-1000), spin::max));
  CHECK(hitWith(0, spin::max) == 0);  // a still paddle clears old spin
  CHECK(near(hitWith(-10, -spin::max), spin::max * std::tanh(10 / spin::fullSpeed)));
}

TEST_CASE("a slow paddle bounces the ball by where it lands, a fast one sends it straight up") {
  const auto launch = [](float velocity, float offset) {
    const Paddle p = paddleAt(350, velocity);
    Ball b = ballOn(p, offset);
    collision::ballPaddle(b, p);
    return heading(b);
  };
  CHECK(near(launch(0, 0), 0));
  CHECK(near(launch(0, 1), ball::maxBounceAngle));
  CHECK(near(launch(spin::spinLaunchSpeed, -0.5f), -ball::maxBounceAngle / 2));
  CHECK(near(launch(spin::spinLaunchSpeed + 0.1f, 1), 0));
  CHECK(near(launch(-spin::spinLaunchSpeed - 0.1f, -1), 0));
}

TEST_CASE("a right swipe through the game loop sends the ball up and curves it left") {
  Game game;
  PointerInput input;
  game.update(input, true);
  Ball& b = game.balls.front();
  game.paddle.velocity = 20;
  b.x = game.paddle.x + game.paddle.width;
  b.y = game.paddle.y() - b.radius - 1;
  b.dx = 0;
  b.dy = 3;
  b.spin = 0;
  game.moveBall(0);  // b is balls[0]
  CHECK(b.spin < 0);
  CHECK(game.spinHit.has_value());
  for (int i = 0; i < 20; ++i) b.update();
  CHECK(b.dx < 0);
}

TEST_CASE("spin turns the direction by the spin times the distance travelled, and never fades in flight") {
  Ball b;
  b.x = 400;
  b.y = 500;
  b.dx = 0;
  b.dy = -10;
  b.spin = -spin::max;
  b.update();
  CHECK(near(heading(b), -spin::max * 10));
  CHECK(near(std::hypot(b.dx, b.dy), 10));

  // keep it away from the walls while it circles
  for (int i = 0; i < 1000; ++i) {
    b.x = 400;
    b.y = 500;
    b.update();
  }
  CHECK(b.spin == -spin::max);
}

TEST_CASE("the same spin flies the same curve at any ball speed") {
  const auto turnAfter = [](float speed, float distance) {
    Ball b;
    b.x = 400;
    b.y = 900;
    b.dx = 0;
    b.dy = -speed;
    b.spin = -spin::max * 0.5f;
    const int ticks = static_cast<int>(distance / speed);
    for (int i = 0; i < ticks; ++i) b.update();
    return heading(b);
  };
  CHECK(near(turnAfter(5, 200), turnAfter(10, 200), 1e-3f));
}

TEST_CASE("even full spin bends the ball into a wall instead of looping it back to the paddle") {
  const Paddle p = paddleAt(350, 1000);
  Ball b = ballOn(p);
  b.dy = 10;
  collision::ballPaddle(b, p);
  const float s = b.spin;
  REQUIRE(s < 0);
  for (int i = 0; i < 300 && b.spin == s && !(b.dy > 0 && b.y >= p.y()); ++i) b.update();
  CHECK(b.spin != s);  // it hit a wall first
  CHECK(b.y < p.y());
}

TEST_CASE("a slow swipe still gets the ball up to the bricks") {
  const Paddle p = paddleAt(350, 8);
  Ball b = ballOn(p);
  b.dy = 10;
  collision::ballPaddle(b, p);
  const float bricksEnd = view::height - paddle::height - paddle::bottomMargin - bricks::minPaddleGap;
  for (int i = 0; i < 200 && b.y > bricksEnd; ++i) b.update();
  CHECK(b.y <= bricksEnd);
  CHECK(b.x < 400);  // curving left on the way
}

TEST_CASE("a ball whose spin runs out at a bounce is turned away from a flat path") {
  Ball b;
  b.x = 2;
  b.y = 200;
  b.dx = -10;
  b.dy = -0.5f;
  b.spin = spin::minSpin * 1.1f;
  b.update();
  CHECK(b.spin == 0);
  CHECK(b.dx > 0);
  CHECK(std::abs(b.dy) >= std::hypot(b.dx, b.dy) * spin::minVerticalRatio - 1e-5f);

  // while it still spins, it may fly flat, since the spin keeps turning it
  b.x = 300;
  b.y = 200;
  b.dx = 10;
  b.dy = -0.1f;
  b.spin = spin::max;
  b.update();
  CHECK(std::abs(b.dy) < std::hypot(b.dx, b.dy) * spin::minVerticalRatio);
}

TEST_CASE("a bounce weakens the spin but keeps its direction") {
  Ball b;
  b.x = 1, b.y = 200, b.dx = -5, b.dy = -3, b.spin = -spin::max;
  b.update();
  CHECK(b.dx > 0);
  CHECK(near(b.spin, -spin::max * spin::bounceFactor));

  b.x = view::width - 1, b.y = 200, b.dx = 5, b.dy = -3, b.spin = spin::max;
  b.update();
  CHECK(near(b.spin, spin::max * spin::bounceFactor));

  b.x = 300, b.y = 1, b.dx = 1, b.dy = -5, b.spin = spin::max;
  b.update();
  CHECK(near(b.spin, spin::max * spin::bounceFactor));

  // a brick bounce as well
  static constexpr levels::LevelMap one = {"one", {"3"}, 1};
  Bricks grid(one);
  Brick& brick = *grid.grid[0][0];
  b.x = brick.x + brick.width / 2, b.y = brick.y + brick.height + b.radius - 1;
  b.dx = 0, b.dy = -5, b.spin = spin::max;
  collision::ballBricks(b, grid);
  CHECK(near(b.spin, spin::max * spin::bounceFactor));
}

TEST_CASE("a spinning ball is pushed along the surface it bounces off, the way its surface turns") {
  const auto bounce = [](float dx, float dy, float s, float nx, float ny) {
    Ball b;
    b.dx = dx, b.dy = dy, b.spin = s;
    b.bounceSpin(nx, ny);
    CHECK(near(std::hypot(b.dx, b.dy), std::hypot(dx, dy)));  // speed is unchanged
    return b;
  };

  Ball b = bounce(5, -5, -spin::max, 1, 0);
  CHECK((b.dx > 0 && -b.dy / b.dx > 1));  // leaves the left wall steeper, going up
  const float up = 5 + spin::bounceKick * std::hypot(5.0f, 5.0f);
  CHECK(near(-b.dy / b.dx, up / 5));

  b = bounce(5, -5, spin::max, 1, 0);
  CHECK(-b.dy / b.dx < 1);  // a clockwise ball is pushed down instead

  b = bounce(-5, -5, -spin::max, -1, 0);
  CHECK(-b.dy / -b.dx < 1);  // the right wall pushes a counter-clockwise ball down

  b = bounce(0, 5, -spin::max, 0, 1);
  CHECK(b.dx > 0);  // the ceiling pushes a counter-clockwise ball right

  b = bounce(5, -5, -spin::max / 2, 1, 0);
  CHECK(-b.dy / b.dx < up / 5);  // less spin, smaller push
}

TEST_CASE("a ball spinning into the side wall climbs it instead of curling back down") {
  const Paddle p = paddleAt(150, 14);
  Ball b = ballOn(p);
  b.dy = 10;
  collision::ballPaddle(b, p);
  const float bricksEnd = view::height - paddle::height - paddle::bottomMargin - bricks::minPaddleGap;
  bool bounced = false;
  for (int i = 0; i < 300 && b.y > bricksEnd; ++i) {
    b.update();
    if (b.dx > 0) bounced = true;
    REQUIRE(b.dy < 0);  // never turns down
  }
  CHECK(bounced);
  CHECK(b.y <= bricksEnd);
}

TEST_CASE("a ball without spin bounces off walls exactly as before") {
  Ball b;
  b.x = 1, b.y = 200, b.dx = -5, b.dy = -3;
  b.update();
  CHECK(b.dx == 5);
  CHECK(b.dy == -3);
  CHECK(b.spin == 0);
}

TEST_CASE("a ball waiting on the paddle has no spin") {
  Game game;
  PointerInput input;
  game.balls.front().spin = 0.02f;
  game.balls.front().recordTrail();
  game.update(input, false);
  CHECK(game.balls.front().spin == 0);
  CHECK(game.balls.front().trail.empty());
}

namespace {

// One ball flying up into the bottom row of bricks, spinning at `strength`
// (a share of the max). Returns how many bricks that one tick broke, and
// whether the brick it aimed at broke.
struct BlastResult {
  bool targetBroken;
  int broken;
};

BlastResult blastSetup(float strength) {
  Game game;
  PointerInput input;
  game.update(input, true);

  float bottom = 0;
  for (auto& row : game.bricks.grid)
    for (auto& c : row)
      if (c) bottom = std::max(bottom, c->y);
  std::vector<Brick*> row;
  for (auto& r : game.bricks.grid)
    for (auto& c : r)
      if (c && c->y == bottom) row.push_back(&*c);
  Brick* target = row[row.size() / 2];

  Ball& b = game.balls.front();
  b.x = target->x + target->width / 2;
  b.y = target->y + target->height + b.radius - 1;
  b.dx = 0, b.dy = -4, b.spin = -spin::max * strength;
  const int total = game.bricks.remaining();
  game.moveBall(0);  // b is balls[0]
  return {!target->alive, total - game.bricks.remaining()};
}

}  // namespace

TEST_CASE("a spinning ball that hits a brick explodes and breaks the bricks around it") {
  const BlastResult r = blastSetup(1);
  CHECK(r.targetBroken);
  CHECK(r.broken > 1);
}

TEST_CASE("more spin makes a bigger blast") {
  CHECK(blastSetup(1).broken > blastSetup(0.3f).broken);
}

TEST_CASE("weak spin or no spin does not explode") {
  CHECK(blastSetup(0).broken == 1);
  CHECK(blastSetup(spin::blast::minStrength * 0.9f).broken == 1);
}
