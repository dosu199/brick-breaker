#include "collision.h"

#include <algorithm>
#include <cmath>

namespace collision {

namespace {
float sign(float v) { return static_cast<float>((v > 0) - (v < 0)); }
}  // namespace

Overlap circleRect(float cx, float cy, float radius, Rectangle rect) {
  const float closestX = std::clamp(cx, rect.x, rect.x + rect.width);
  const float closestY = std::clamp(cy, rect.y, rect.y + rect.height);
  const float distX = cx - closestX;
  const float distY = cy - closestY;
  return {distX * distX + distY * distY < radius * radius, distX, distY};
}

bool ballPaddle(Ball& ball, const Paddle& paddle) {
  const float py = paddle.y();
  const bool hit = ball.dy > 0 &&
                   ball.y + ball.radius >= py &&
                   ball.y - ball.radius <= py + paddle.height &&
                   ball.x + ball.radius >= paddle.x &&
                   ball.x - ball.radius <= paddle.x + paddle.width;
  if (!hit) return false;

  // Where the ball lands sets the launch angle, as in classic Breakout. A
  // fast swipe overrides that: the ball leaves straight up and its spin alone
  // decides where it goes.
  const float paddleCenter = paddle.x + paddle.width / 2;
  const float offset = std::clamp((ball.x - paddleCenter) / (paddle.width / 2), -1.0f, 1.0f);
  const float angle =
      std::abs(paddle.velocity) > config::spin::spinLaunchSpeed ? 0 : offset * config::ball::maxBounceAngle;
  const float speed = std::hypot(ball.dx, ball.dy);
  ball.dx = speed * std::sin(angle);
  ball.dy = -speed * std::cos(angle);
  ball.spinFromPaddle(paddle.velocity);
  ball.y = py - ball.radius;
  return true;
}

std::vector<BrickHit> ballBricks(Ball& ball, Bricks& bricks) {
  std::vector<BrickHit> hits;
  for (auto& row : bricks.grid) {
    for (auto& cell : row) {
      if (!cell || !cell->alive) continue;
      Brick& brick = *cell;

      const Overlap o = circleRect(ball.x, ball.y, ball.radius, {brick.x, brick.y, brick.width, brick.height});
      if (!o.hit) continue;

      // A Ricochet charge adds a point of damage and lets the ball smash
      // through a brick it breaks instead of bouncing.
      const bool charged = !ball.fireball && ball.charges > 0;
      if (charged) --ball.charges;
      const int damage = brick.hit(ball.fireball ? brick.hitsLeft : ball.damage + (charged ? 1 : 0));
      hits.push_back({&brick, damage, !brick.alive});

      // A fireball flies on through, breaking everything it touches.
      if (ball.fireball || (charged && !brick.alive)) continue;

      // Bounce off the side the ball came in from.
      if (std::abs(o.distX) > std::abs(o.distY)) {
        ball.dx = -ball.dx;
        ball.bounceSpin(sign(o.distX), 0);
      } else {
        ball.dy = -ball.dy;
        ball.bounceSpin(0, sign(o.distY));
      }
      return hits;
    }
  }
  return hits;
}

bool ballBarrier(Ball& ball, float barrierY) {
  if (ball.dy <= 0 || ball.y + ball.radius < barrierY) return false;
  ball.y = barrierY - ball.radius;
  ball.dy = -ball.dy;
  ball.bounceSpin(0, -1);
  return true;
}

bool paddlePowerUp(const PowerUp& powerUp, const Paddle& paddle) {
  return circleRect(powerUp.x, powerUp.y, powerUp.radius, {paddle.x, paddle.y(), paddle.width, paddle.height}).hit;
}

}  // namespace collision
