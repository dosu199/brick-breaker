#include "ball.h"

#include <cmath>

#include "draw.h"
#include "paddle.h"

void Ball::reset(const Paddle& paddle) {
  x = paddle.x + paddle.width / 2;
  y = paddle.y() - radius;
  // straight up, at the same speed the old diagonal launch had
  dx = 0;
  dy = -std::hypot(speed, speed);
  startTick();
}

void Ball::startTick() {
  prevX = x;
  prevY = y;
}

float Ball::distancePerTick() const { return std::hypot(dx, dy) * speedScale; }

void Ball::update(float step) {
  x += dx * speedScale * step;
  y += dy * speedScale * step;

  const float maxX = config::view::width - radius;
  if (x < radius) {
    x = radius;
    dx = std::abs(dx);
  } else if (x > maxX) {
    x = maxX;
    dx = -std::abs(dx);
  }
  if (y < radius) {
    y = radius;
    dy = std::abs(dy);
  }
}

// Turns the ball away from a flat, endless sideways rally.
void Ball::keepVertical() {
  const float s = std::hypot(dx, dy);
  const float minDy = s * config::spin::minVerticalRatio;
  if (std::abs(dy) >= minDy) return;
  dy = (dy > 0 ? 1.0f : -1.0f) * minDy;
  dx = (dx < 0 ? -1.0f : 1.0f) * std::sqrt(s * s - minDy * minDy);
}

void Ball::draw(float blend) const {
  const Vector2 at = {prevX + (x - prevX) * blend, prevY + (y - prevY) * blend};
  draw::glowCircle(at, radius, config::ball::color, config::ball::glowColor, config::ball::glowBlur);
  // white core, like the sprite
  DrawCircleV(at, radius * 0.55f, Fade(WHITE, 0.85f));
}
