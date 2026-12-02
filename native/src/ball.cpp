#include "ball.h"

#include <algorithm>
#include <cmath>

#include "draw.h"
#include "sprites.h"
#include "paddle.h"

namespace {
constexpr float radToDeg = 180.0f / config::pi;
}

Ball Ball::split(float turn) const {
  Ball copy;
  copy.x = copy.prevX = x;
  copy.y = copy.prevY = y;
  copy.speed = speed;
  copy.speedScale = speedScale;
  copy.fireball = fireball;
  copy.damage = damage;
  copy.maxCharges = maxCharges;
  copy.spin = spin;
  copy.angle = copy.prevAngle = angle;
  copy.dx = dx;
  copy.dy = dy;
  Ball a = copy;
  Ball b = copy;
  a.rotate(turn);
  b.rotate(-turn);
  return std::abs(a.dy) >= std::abs(b.dy) ? a : b;
}

void Ball::reset(const Paddle& paddle) {
  x = paddle.x + paddle.width / 2;
  y = paddle.y() - radius;
  // straight up, at the same speed the old diagonal launch had
  dx = 0;
  dy = -std::hypot(speed, speed);
  spin = 0;
  trail.clear();
  startTick();
}

void Ball::startTick() {
  prevX = x;
  prevY = y;
  prevAngle = angle;
}

float Ball::distancePerTick() const { return std::hypot(dx, dy) * speedScale; }

void Ball::spinFromPaddle(float paddleVelocity) {
  spin = -config::spin::max * std::tanh(paddleVelocity / config::spin::fullSpeed);
  if (std::abs(spin) < config::spin::minSpin) spin = 0;
}

// The spinning ball rubs on the surface, and the friction pushes it along the
// surface. A counter-clockwise ball's left side moves down, so the left wall
// pushes it up and it climbs the wall. The friction also weakens the spin, but
// the ball keeps spinning the same way.
void Ball::bounceSpin(float nx, float ny) {
  if (spin == 0) return;
  const float s = std::hypot(dx, dy);
  const float push = -(spin / config::spin::max) * config::spin::bounceKick * s;
  const float ndx = dx + push * ny;
  const float ndy = dy - push * nx;
  const float scale = s / std::hypot(ndx, ndy);
  dx = ndx * scale;
  dy = ndy * scale;

  spin *= config::spin::bounceFactor;
  if (std::abs(spin) >= config::spin::minSpin) return;
  spin = 0;
  keepVertical();
}

void Ball::rotate(float radians) {
  const float c = std::cos(radians);
  const float s = std::sin(radians);
  const float ndx = dx * c - dy * s;
  const float ndy = dx * s + dy * c;
  dx = ndx;
  dy = ndy;
}

// The direction turns by the spin times the distance the ball moves, at
// constant speed, so a given spin flies the same curve at any ball speed.
void Ball::applySpin(float step) {
  if (spin == 0) return;
  rotate(spin * distancePerTick() * step);
  angle += (spin / config::spin::max) * config::spin::visualTurn * step;
}

float Ball::spinStrength() const { return std::min(1.0f, std::abs(spin) / config::spin::max); }

// Turns a ball that has lost its spin away from a flat, endless sideways rally.
void Ball::keepVertical() {
  const float s = std::hypot(dx, dy);
  const float minDy = s * config::spin::minVerticalRatio;
  if (std::abs(dy) >= minDy) return;
  dy = (dy > 0 ? 1.0f : -1.0f) * minDy;
  dx = (dx < 0 ? -1.0f : 1.0f) * std::sqrt(s * s - minDy * minDy);
}

void Ball::recordTrail() {
  trail.push_back({x, y});
  if (trail.size() > static_cast<size_t>(config::spin::trailLength)) trail.pop_front();
}

void Ball::update(float step) {
  applySpin(step);
  x += dx * speedScale * step;
  y += dy * speedScale * step;

  const float maxX = config::view::width - radius;
  if (x < radius) {
    x = radius;
    dx = std::abs(dx);
    charge();
    bounceSpin(1, 0);
  } else if (x > maxX) {
    x = maxX;
    dx = -std::abs(dx);
    charge();
    bounceSpin(-1, 0);
  }
  if (y < radius) {
    y = radius;
    dy = std::abs(dy);
    charge();
    bounceSpin(0, 1);
  }
}

// --- drawing ----------------------------------------------------------------

void Ball::draw(float blend) const {
  const Vector2 at = {prevX + (x - prevX) * blend, prevY + (y - prevY) * blend};
  const float angleNow = prevAngle + (angle - prevAngle) * blend;

  if (spin != 0) {
    drawTrail();
    drawAura(at, angleNow);
  }
  if (!drawSprite(at)) drawShape(at);
  drawMarker(at, angleNow);
  if (charges > 0) drawCharges(at);
}

// Without the sprites: a glowing circle, and flames behind a fireball.
void Ball::drawShape(Vector2 at) const {
  if (fireball) {
    drawFlames(at);
    draw::glowCircle(at, radius, config::ball::fireballColor, config::ball::fireballGlowColor,
                     config::ball::glowBlur * 1.4f);
    DrawCircleV(at, radius * 0.55f, Fade({0xfe, 0xf0, 0x8a, 255}, 0.9f));  // hot yellow core
  } else {
    draw::glowCircle(at, radius, config::ball::color, config::ball::glowColor, config::ball::glowBlur);
    DrawCircleV(at, radius * 0.55f, Fade(WHITE, 0.85f));  // white core, like the sprite
  }
}

// A tail of shrinking, fading flames behind a fireball, pointing away from
// where it's going (the browser version draws a flame sprite turned the same way).
void Ball::drawFlames(Vector2 at) const {
  const float s = std::hypot(dx, dy);
  if (s == 0) return;
  const Vector2 back = {-dx / s, -dy / s};
  BeginBlendMode(BLEND_ADDITIVE);
  constexpr int flames = 7;
  for (int i = flames; i >= 1; --i) {
    const float t = static_cast<float>(i) / flames;
    const float dist = radius * 2.6f * t;
    const Vector2 c = {at.x + back.x * dist, at.y + back.y * dist};
    const Color color = ColorLerp(config::ball::fireballColor, {0xef, 0x44, 0x44, 255}, t);
    DrawCircleV(c, radius * (1.1f - 0.75f * t), Fade(color, 0.55f * (1 - t) + 0.1f));
  }
  EndBlendMode();
}

// A fading tail that shows the curve; it dims as the spin fades.
void Ball::drawTrail() const {
  const float strength = spinStrength();
  BeginBlendMode(BLEND_ADDITIVE);
  const float n = static_cast<float>(trail.size());
  for (size_t i = 0; i < trail.size(); ++i) {
    const float age = (static_cast<float>(i) + 1) / n;
    DrawCircleV({trail[i].x, trail[i].y}, radius * (0.35f + 0.5f * age),
                Fade(config::spin::trailColor, 0.45f * strength * age));
  }
  EndBlendMode();
}

// A glow and two swirling arcs that grow with the spin and turn with the ball,
// so a strongly spinning ball looks more powerful.
void Ball::drawAura(Vector2 at, float angleNow) const {
  const float strength = spinStrength();
  const float r = radius * (1.3f + 1.2f * strength);
  BeginBlendMode(BLEND_ADDITIVE);
  DrawCircleV(at, r, Fade(config::spin::auraColor, 0.12f + 0.28f * strength));

  const float width = 1.5f + 2.5f * strength;
  const float sweep = 0.6f + 1.4f * strength;
  const Color arc = Fade(config::spin::auraColor, 0.5f + 0.5f * strength);
  for (const float offset : {0.0f, config::pi}) {
    const float start = angleNow + offset;
    const float from = spin > 0 ? start - sweep : start;
    DrawRing(at, r - width / 2, r + width / 2, from * radToDeg, (from + sweep) * radToDeg, 16, arc);
  }
  EndBlendMode();
}

// A line from the centre to the edge, so you can see the ball turn. A spinning
// ball also gets a faded wedge over the angle the line swept in the last tick,
// like a motion blur, so fast spin reads as a smooth blur.
void Ball::drawMarker(Vector2 at, float angleNow) const {
  if (spin != 0) {
    const float sweep = (spin / config::spin::max) * config::spin::visualTurn;
    const float a = angleNow - sweep;
    DrawCircleSector(at, radius, std::min(a, angleNow) * radToDeg, std::max(a, angleNow) * radToDeg, 16,
                     Fade(config::spin::markerColor, 0.35f));
  }
  const Vector2 tip = {at.x + std::cos(angleNow) * radius, at.y + std::sin(angleNow) * radius};
  const float width = std::max(2.0f, radius * 0.3f);
  DrawLineEx(at, tip, width, config::spin::markerColor);
  DrawCircleV(tip, width / 2, config::spin::markerColor);  // round cap
}

// One ring per stored Ricochet charge.
void Ball::drawCharges(Vector2 at) const {
  for (int i = 0; i < charges; ++i) {
    const float r = radius + 4 + i * 4.0f;
    DrawRing(at, r - 1, r + 1, 0, 360, 36, Fade(config::ball::chargeColor, 0.9f - i * 0.35f));
  }
}

// The orb sprite, or the comet for a fireball: 3x the ball's size and turned
// so its tail trails behind. False when the sprite isn't loaded.
bool Ball::drawSprite(Vector2 at) const {
  const Texture2D* sprite = sprites::get(fireball ? sprites::Id::BallFire : sprites::Id::Ball);
  if (!sprite) return false;
  const Color glow = fireball ? config::ball::fireballGlowColor : config::ball::glowColor;
  draw::glowCircle(at, radius, BLANK, glow, config::ball::glowBlur);
  const float size = radius * 2 * (fireball ? config::ball::fireballSpriteScale : 1);
  const float turn = fireball ? std::atan2(dy, dx) * radToDeg : 0;
  DrawTexturePro(*sprite, {0, 0, static_cast<float>(sprite->width), static_cast<float>(sprite->height)},
                 {at.x, at.y, size, size}, {size / 2, size / 2}, turn, WHITE);
  return true;
}
