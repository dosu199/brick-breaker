#pragma once

#include <optional>
#include <vector>

#include "config.h"

// Port of src/bricks.ts.
struct Brick {
  float x = 0, y = 0, width = 0, height = 0;
  Color color{};
  int maxHits = 1;
  int hitsLeft = 1;
  bool alive = true;
  int row = 0, col = 0;
  // The level intro: how far above its spot the brick is drawn (negative),
  // how fast it's falling, and the ticks before it starts to drop. Only the
  // drawing uses these; collisions always use `y`.
  float dropY = 0, dropSpeed = 0;
  int dropDelay = 0;
  bool landed = true;

  bool isArmored() const { return maxHits > 1; }
  // Takes up to `damage` hits and returns how many it actually took.
  int hit(int damage);
  // 0 for an undamaged brick, up to config::bricks::crackStages.
  int crackStage() const;
  void draw() const;
};

// A brick the ball hit this tick.
struct BrickHit {
  Brick* brick;
  int damage;
  bool destroyed;
};

struct Bricks {
  int rows = 0, cols = 0;
  // Row by row; an empty cell has no brick.
  std::vector<std::vector<std::optional<Brick>>> grid;
  float brickWidth = 0, gap = 0, rowHeight = 0;

  explicit Bricks(const config::levels::LevelMap& map);

  // The live bricks in the 8 cells around `brick`.
  std::vector<Brick*> neighbors(const Brick& brick);
  int remaining() const;
  void draw() const;

 private:
  void layout();
};
