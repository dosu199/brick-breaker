#pragma once

#include "config.h"

// Port of src/powerup.ts: a badge that falls from a broken brick.
struct PowerUp {
  float x = 0, y = 0;
  PowerUpKind kind = PowerUpKind::Expand;
  float radius = config::powerUps::radius;
  bool alive = true;

  // Picks a type by rarity. `roll` is a random number in [0, 1).
  static PowerUpKind pickType(float roll);

  void update() { y += config::powerUps::fallSpeed; }
  bool isBelowScreen() const { return y - radius > config::view::height; }
  void draw() const;
};
