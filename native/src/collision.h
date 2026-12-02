#pragma once

#include <vector>

#include "ball.h"
#include "bricks.h"
#include "paddle.h"
#include "powerup.h"

// Port of src/collision.ts.
namespace collision {

struct Overlap {
  bool hit;
  float distX, distY;  // from the closest point on the rect to the circle's centre
};

Overlap circleRect(float cx, float cy, float radius, Rectangle rect);

// Bounces a falling ball off the paddle. Where it lands sets the angle, as in
// classic Breakout.
bool ballPaddle(Ball& ball, const Paddle& paddle);

// Hits the first live brick the ball overlaps and bounces off it. A fireball
// instead breaks every brick it overlaps and doesn't bounce.
std::vector<BrickHit> ballBricks(Ball& ball, Bricks& bricks);

// Bounces a falling ball off the barrier line at `barrierY`.
bool ballBarrier(Ball& ball, float barrierY);

bool paddlePowerUp(const PowerUp& powerUp, const Paddle& paddle);

}  // namespace collision
