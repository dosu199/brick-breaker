#include "paddle.h"

#include <algorithm>

#include "draw.h"

Paddle::Paddle() { history.push_back(x); }

void Paddle::update(PointerInput& input) {
  const float worldWidth = config::view::width;
  const float mouseX = reversed ? worldWidth - input.mouseX : input.mouseX;
  const float maxX = worldWidth - width;
  const float wantedX = mouseX - width / 2;
  x = std::clamp(wantedX, 0.0f, maxX);

  // Hitting a wall stops the paddle dead: it loses all its speed, and the
  // mouse position is pulled back to the wall so that any movement the other
  // way moves the paddle at once.
  if (wantedX != x) {
    velocity = 0;
    history.assign(1, x);
    const float center = x + width / 2;
    input.mouseX = reversed ? worldWidth - center : center;
    return;
  }

  // Averaged over a short window: mouse input and game ticks don't line up,
  // so a single tick's movement jumps around, and the same swipe would give
  // a different spin every time.
  history.push_back(x);
  if (history.size() > static_cast<size_t>(config::spin::paddleWindow + 1)) history.pop_front();
  velocity = (x - history.front()) / std::max<float>(1, static_cast<float>(history.size() - 1));
}

void Paddle::draw() const {
  const Color glow = reversed ? config::paddle::reversedGlowColor : config::paddle::glowColor;
  draw::glowRect({x, y(), width, height}, height / 2, config::paddle::color, glow, config::paddle::glowBlur);
}
