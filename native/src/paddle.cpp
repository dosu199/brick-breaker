#include "paddle.h"

#include <algorithm>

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
  const Rectangle body = {x, y(), width, height};

  // A soft glow: a few widening, fading copies of the paddle behind it.
  constexpr int layers = 6;
  for (int i = layers; i >= 1; --i) {
    const float grow = config::paddle::glowBlur * i / layers;
    const Rectangle r = {body.x - grow, body.y - grow, body.width + 2 * grow, body.height + 2 * grow};
    const float roundness = 1.0f;  // fully rounded ends
    DrawRectangleRounded(r, roundness, 12, Fade(glow, 0.06f));
  }
  DrawRectangleRounded(body, 1.0f, 12, config::paddle::color);
}
