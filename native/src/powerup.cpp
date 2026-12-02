#include "powerup.h"

#include <cmath>

#include "draw.h"
#include "sprites.h"

PowerUpKind PowerUp::pickType(float roll) {
  float total = 0;
  for (const auto& t : config::powerUps::types) total += t.weight;
  float remaining = roll * total;
  for (const auto& t : config::powerUps::types) {
    remaining -= t.weight;
    if (remaining < 0) return t.kind;
  }
  return config::powerUps::types.back().kind;
}

namespace {

// The icons are the paths from img/pu-*.svg, drawn with lines. The SVGs are
// 66x66 with the icon scaled by 0.62 around the centre; `Icon` maps those
// coordinates onto the badge.
struct Icon {
  Vector2 center;
  float scale;  // game units per SVG unit, for the icon layer
  Color color;
  float width;

  Vector2 p(float x, float y) const { return {center.x + (x - 33) * scale, center.y + (y - 33) * scale}; }
  void line(float x1, float y1, float x2, float y2, float w = 0) const {
    const float lw = w > 0 ? w : width;
    DrawLineEx(p(x1, y1), p(x2, y2), lw, color);
    DrawCircleV(p(x1, y1), lw / 2, color);  // round caps and joins
    DrawCircleV(p(x2, y2), lw / 2, color);
  }
};

void drawIcon(PowerUpKind kind, const Icon& i) {
  switch (kind) {
    case PowerUpKind::Expand:
      i.line(11, 33, 55, 33);
      i.line(11, 33, 19, 25), i.line(11, 33, 19, 41);
      i.line(55, 33, 47, 25), i.line(55, 33, 47, 41);
      break;
    case PowerUpKind::Shrink:
      i.line(9, 33, 26, 33), i.line(26, 33, 18, 25), i.line(26, 33, 18, 41);
      i.line(57, 33, 40, 33), i.line(40, 33, 48, 25), i.line(40, 33, 48, 41);
      break;
    case PowerUpKind::Fast:
      i.line(17, 20, 30, 33), i.line(30, 33, 17, 46);
      i.line(34, 20, 47, 33), i.line(47, 33, 34, 46);
      break;
    case PowerUpKind::Slow:  // an hourglass
      i.line(21, 15, 45, 15), i.line(21, 51, 45, 51);
      i.line(24, 16, 33, 33), i.line(33, 33, 24, 50);
      i.line(42, 16, 33, 33), i.line(33, 33, 42, 50);
      DrawTriangle(i.p(27, 49), i.p(39, 49), i.p(33, 43), i.color);
      break;
    case PowerUpKind::Magnet: {
      i.line(18, 14, 18, 33), i.line(48, 14, 48, 33);
      const float r = 15 * i.scale;
      DrawRing(i.p(33, 33), r - i.width / 2, r + i.width / 2, 0, 180, 16, i.color);
      i.line(14, 14, 23, 14, i.width * 7 / 6), i.line(43, 14, 52, 14, i.width * 7 / 6);
      break;
    }
    case PowerUpKind::Reverse:
      i.line(14, 25, 50, 25), i.line(42, 17, 50, 25), i.line(50, 25, 42, 33);
      i.line(52, 43, 16, 43), i.line(24, 35, 16, 43), i.line(16, 43, 24, 51);
      break;
    case PowerUpKind::Fireball:  // a flame: round base with a pointed top
      DrawCircleV(i.p(33, 38), 12 * i.scale, i.color);
      DrawTriangle(i.p(33, 12), i.p(22, 32), i.p(45, 34), i.color);
      DrawTriangle(i.p(22, 25), i.p(21, 36), i.p(28, 34), i.color);
      break;
    case PowerUpKind::Barrier:
      i.line(10, 48, 56, 48);
      i.line(33, 40, 33, 16, i.width * 5 / 6);
      i.line(24, 25, 33, 16, i.width * 5 / 6), i.line(33, 16, 42, 25, i.width * 5 / 6);
      break;
    case PowerUpKind::ExtraLife: {  // a heart
      const float r = 9.5f * i.scale;
      DrawCircleV(i.p(24.5f, 27), r, i.color);
      DrawCircleV(i.p(41.5f, 27), r, i.color);
      DrawTriangle(i.p(15.3f, 29.5f), i.p(33, 51), i.p(50.7f, 29.5f), i.color);
      break;
    }
  }
}

}  // namespace

// A dark hexagon with a coloured rim and the type's icon, like img/pu-*.svg.
void PowerUp::draw() const {
  const Color color = config::powerUps::typeOf(kind).color;
  const Vector2 c = {x, y};
  const float s = radius * 2 / 66;  // game units per SVG unit
  constexpr float hexRadius = 30.5f;

  // glow
  for (int i = 6; i >= 1; --i) {
    DrawPoly(c, 6, (hexRadius + config::powerUps::glowBlur * i / 6 / s) * s, 30, Fade(color, 0.06f));
  }
  if (const Texture2D* sprite = sprites::powerUp(kind)) {
    sprites::draw(*sprite, {x - radius, y - radius, radius * 2, radius * 2});
    return;
  }
  DrawPoly(c, 6, hexRadius * s, 30, {0x07, 0x0b, 0x1a, 230});
  DrawPolyLinesEx(c, 6, hexRadius * s, 30, 3.5f * s, color);
  DrawPolyLinesEx(c, 6, 24 * s, 30, 1.5f * s, Fade(color, 0.35f));

  // the icon's light tint: the type colour mixed most of the way to white
  const Color tint = ColorLerp(color, WHITE, 0.8f);
  drawIcon(kind, {c, s * 0.62f, tint, std::max(1.2f, 6 * s * 0.62f)});
}
