#pragma once

#include <deque>

#include "config.h"

struct Paddle;

// Port of src/ball.ts.
struct Ball {
  float radius = config::ball::radius;
  float x = 0, y = 0;
  float dx = 0, dy = 0;
  float speed = config::ball::speed;
  float speedScale = 1;
  int damage = 1;
  // Ricochet: wall bounces store charges, up to `maxCharges`.
  int charges = 0;
  int maxCharges = 0;
  // A fireball breaks every brick it touches in one hit and flies on through.
  bool fireball = false;
  // How much the direction turns per unit travelled, in radians; positive is clockwise.
  float spin = 0;
  // Which way the marker line on the ball points; spin turns it.
  float angle = -config::pi / 2;
  // Where the ball was at the start of the tick, to draw it between ticks.
  float prevX = 0, prevY = 0, prevAngle = -config::pi / 2;
  struct Point {
    float x, y;
  };
  std::deque<Point> trail;

  // A second ball at the same spot, turned by `angle` either way. The turn
  // that keeps it moving more vertically wins, so it can't end up sliding
  // sideways forever.
  Ball split(float angle) const;
  void charge() {
    if (charges < maxCharges) ++charges;
  }

  // On the paddle, ready to launch straight up, with no spin.
  void reset(const Paddle& paddle);
  void startTick();
  float distancePerTick() const;
  // Moves `step` of a tick, curving by the spin, and bounces off the walls and ceiling.
  void update(float step = 1);

  // A paddle hit sets the spin from the paddle's speed and replaces any old
  // spin. A paddle moving right spins the ball counter-clockwise (negative).
  void spinFromPaddle(float paddleVelocity);
  // Called after a bounce, once the ball has been reflected. (nx, ny) points
  // from the surface toward the ball, e.g. (1, 0) for the left wall.
  void bounceSpin(float nx, float ny);
  void rotate(float radians);
  void applySpin(float step);
  // How strong the spin is, from 0 to 1.
  float spinStrength() const;
  void keepVertical();
  void recordTrail();

  bool isBelowScreen() const { return y - radius > config::view::height; }
  // `blend` is how far the frame is between the last tick and the next, 0 to 1.
  void draw(float blend) const;

 private:
  bool drawSprite(Vector2 at) const;
  void drawShape(Vector2 at) const;
  void drawFlames(Vector2 at) const;
  void drawTrail() const;
  void drawAura(Vector2 at, float angleNow) const;
  void drawMarker(Vector2 at, float angleNow) const;
  void drawCharges(Vector2 at) const;
};
