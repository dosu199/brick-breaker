#pragma once

#include "config.h"

struct Paddle;

// Port of src/ball.ts, without spin, fireball and Ricochet charges for now.
struct Ball {
  float radius = config::ball::radius;
  float x = 0, y = 0;
  float dx = 0, dy = 0;
  float speed = config::ball::speed;
  float speedScale = 1;
  int damage = 1;
  // Where the ball was at the start of the tick, to draw it between ticks.
  float prevX = 0, prevY = 0;

  // On the paddle, ready to launch straight up.
  void reset(const Paddle& paddle);
  void startTick();
  float distancePerTick() const;
  // Moves `step` of a tick and bounces off the walls and ceiling.
  void update(float step);
  void keepVertical();
  bool isBelowScreen() const { return y - radius > config::view::height; }
  // `blend` is how far the frame is between the last tick and the next, 0 to 1.
  void draw(float blend) const;
};
