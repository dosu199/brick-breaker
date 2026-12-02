#pragma once

#include <random>
#include <vector>

#include <box2d/box2d.h>

#include "config.h"

// Shards that tumble off a broken brick, and at game over the whole wall of
// bricks crashing down, simulated with Box2D. They bounce off the walls and
// the paddle and fall out of the field. It's only for looks: the ball, the
// bricks and the score never see it. There's no browser version.
class Debris {
 public:
  // A whole brick for collapse().
  struct Piece {
    Rectangle box;
    Color color;
    bool armored;
  };

  Debris();
  ~Debris();
  Debris(const Debris&) = delete;
  Debris& operator=(const Debris&) = delete;

  // Breaks a brick at (x, y, width, height) into a few shards of `color`.
  void shatter(Rectangle brick, Color color);
  // Game over: the bricks hang where they are, then let go one by one,
  // bottom rows first, and crash down.
  void collapse(const std::vector<Piece>& bricks);
  // One 60 Hz tick. The paddle box pushes what it meets.
  void update(Rectangle paddle);
  // `blend` is how far between ticks we are, like the ball.
  void draw(float blend) const;
  void clear();
  size_t size() const { return shards.size(); }
  // How many whole bricks have let go and are falling.
  int released() const;
  // True while a collapsing wall has a floor to pile up on.
  bool hasFloor() const { return B2_IS_NON_NULL(floor); }

 private:
  struct Shard {
    b2BodyId body;
    float width, height;
    Color color;
    bool whole;    // a whole brick from collapse(), drawn with the brick sprite
    bool armored;
    int age;
    int releaseAt;  // a whole brick hangs (no gravity) until this age
    int life;       // removed after this many ticks...
    int fadeTicks;  // ...fading out over the last few
    // where it was at the start of the tick, to draw it between ticks
    b2Vec2 prevPosition;
    float prevAngle;
  };

  b2WorldId world;
  b2BodyId paddle;
  float paddleWidth = 0;
  // The floor a collapsing wall piles up on, and the ticks until it gives way.
  b2BodyId floor = b2_nullBodyId;
  int floorTicks = 0;
  std::vector<Shard> shards;
  std::mt19937 rng{std::random_device{}()};

  float random(float from, float to) { return std::uniform_real_distribution<float>(from, to)(rng); }
  b2BodyId addBody(Rectangle box, float angle, b2Vec2 velocity, float spin, float gravityScale);
  void removeAt(size_t index);
  void removeFloor();
  void drawShard(const Shard& s, float x, float y, float degrees, float fade) const;
};
