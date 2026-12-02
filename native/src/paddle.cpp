#include "paddle.h"

#include <algorithm>

#include "draw.h"
#include "sprites.h"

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
  const Rectangle r = {x, y(), width, height};
  const Texture2D* sprite = sprites::get(sprites::Id::Paddle);
  if (!sprite) {
    draw::glowRect(r, height / 2, config::paddle::color, glow, config::paddle::glowBlur);
    return;
  }
  // The glow alone, then the sprite in three slices: the engine pods at
  // each end keep their shape and the hull between them stretches.
  draw::glowRect(r, height / 2, BLANK, glow, config::paddle::glowBlur);
  const float srcW = static_cast<float>(sprite->width);
  const float srcH = static_cast<float>(sprite->height);
  const float srcCap = srcH;
  const float cap = height;
  const float middle = width - 2 * cap;
  sprites::drawPart(*sprite, {0, 0, srcCap, srcH}, {x, r.y, cap, height});
  sprites::drawPart(*sprite, {srcCap, 0, srcW - 2 * srcCap, srcH}, {x + cap, r.y, middle, height});
  sprites::drawPart(*sprite, {srcW - srcCap, 0, srcCap, srcH}, {x + cap + middle, r.y, cap, height});
}
