#pragma once

#include <deque>

#include "config.h"

// Where the player wants the paddle, in game units. Port of Input in src/input.ts.
struct PointerInput {
  float mouseX = config::view::width / 2;
};

// Port of src/paddle.ts.
struct Paddle {
  float width = config::paddle::width;
  float height = config::paddle::height;
  float x = (config::view::width - config::paddle::width) / 2;
  bool reversed = false;
  // Average movement per tick over the last few ticks; positive is to the right.
  float velocity = 0;

  Paddle();

  float y() const { return config::view::height - height - config::paddle::bottomMargin; }
  void setScale(float scale) { width = config::paddle::width * scale; }

  void update(PointerInput& input);
  void draw() const;

 private:
  std::deque<float> history;
};
