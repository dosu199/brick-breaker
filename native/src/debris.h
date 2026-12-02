#pragma once

#include <random>
#include <vector>

#include <box2d/box2d.h>

#include "config.h"

// Shards that tumble off a broken brick, bounce off the walls and the paddle
// and fall out of the field, simulated with Box2D. It's only for looks: the
// ball, the bricks and the score never see it. There's no browser version.
class Debris {
 public:
  Debris();
  ~Debris();
  Debris(const Debris&) = delete;
  Debris& operator=(const Debris&) = delete;

  // Breaks a brick at (x, y, width, height) into a few shards of `color`.
  void shatter(Rectangle brick, Color color);
  // One 60 Hz tick. The paddle box pushes shards it meets.
  void update(Rectangle paddle);
  // `blend` is how far between ticks we are, like the ball.
  void draw(float blend) const;
  void clear();
  size_t size() const { return shards.size(); }

 private:
  struct Shard {
    b2BodyId body;
    float width, height;
    Color color;
    int age;
    // where it was at the start of the tick, to draw it between ticks
    b2Vec2 prevPosition;
    float prevAngle;
  };

  b2WorldId world;
  b2BodyId paddle;
  float paddleWidth = 0;
  std::vector<Shard> shards;
  std::mt19937 rng{std::random_device{}()};

  float random(float from, float to) { return std::uniform_real_distribution<float>(from, to)(rng); }
  void removeAt(size_t index);
};
