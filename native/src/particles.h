#pragma once

#include <random>
#include <vector>

#include "config.h"

// Port of src/particles.ts: sparks from broken bricks, and the shockwave ring
// a full-strength burst leaves.
struct Particles {
  struct Spark {
    float x, y, dx, dy;
    int life, maxLife;
    float size;
    Color color;
  };
  struct Ring {
    float x, y, maxRadius;
    int life, maxLife;
    Color color;
  };

  std::vector<Spark> sparks;
  std::vector<Ring> rings;

  void clear() {
    sparks.clear();
    rings.clear();
  }
  // Sparks inside the box (x, y, width, height). `strength` scales the count;
  // only a burst of strength 1 or more leaves a ring.
  void burst(float x, float y, float width, float height, Color color, float strength = 1);
  void update();
  void draw() const;

 private:
  std::mt19937 rng{std::random_device{}()};
  float random01() { return std::uniform_real_distribution<float>(0.0f, 1.0f)(rng); }
};

// Port of src/starfield.ts: stars drifting down the field, nearer ones faster
// and brighter, twinkling a little.
struct Starfield {
  struct Star {
    float x, y, depth, size, speed, phase;
  };
  std::vector<Star> stars;

  Starfield();
  void update();
  // `unitsPerPixel` keeps every star at least a pixel big.
  void draw(float unitsPerPixel) const;

 private:
  std::mt19937 rng{std::random_device{}()};
  float random01() { return std::uniform_real_distribution<float>(0.0f, 1.0f)(rng); }
  Star createStar(float y);
};
