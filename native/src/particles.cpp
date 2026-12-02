#include "particles.h"

#include <algorithm>
#include <cmath>

void Particles::burst(float x, float y, float width, float height, Color color, float strength) {
  using namespace config::particles;
  const int n = static_cast<int>(std::lround(count * strength));
  for (int i = 0; i < n; ++i) {
    const float angle = random01() * config::pi * 2;
    const float velocity = speed * (0.3f + random01() * 0.7f);
    const int sparkLife = static_cast<int>(life * (0.6f + random01() * 0.4f));
    Spark s;
    s.x = x + random01() * width;
    s.y = y + random01() * height;
    s.dx = std::cos(angle) * velocity;
    s.dy = std::sin(angle) * velocity;
    s.life = s.maxLife = std::max(1, sparkLife);
    s.size = minSize + random01() * (maxSize - minSize);
    s.color = random01() < sparkChance ? WHITE : color;
    sparks.push_back(s);
  }
  if (sparks.size() > max) sparks.erase(sparks.begin(), sparks.begin() + static_cast<std::ptrdiff_t>(sparks.size() - max));
  if (strength < 1) return;

  rings.push_back({x + width / 2, y + height / 2, std::max(width, height) * ringScale, ringLife, ringLife, color});
}

void Particles::update() {
  using namespace config::particles;
  for (Spark& s : sparks) {
    s.dx *= drag;
    s.dy = s.dy * drag + gravity;
    s.x += s.dx;
    s.y += s.dy;
    --s.life;
  }
  for (Ring& r : rings) --r.life;
  sparks.erase(std::remove_if(sparks.begin(), sparks.end(), [](const Spark& s) { return s.life <= 0; }), sparks.end());
  rings.erase(std::remove_if(rings.begin(), rings.end(), [](const Ring& r) { return r.life <= 0; }), rings.end());
}

void Particles::draw() const {
  if (sparks.empty() && rings.empty()) return;
  BeginBlendMode(BLEND_ADDITIVE);
  for (const Ring& r : rings) {
    const float remaining = static_cast<float>(r.life) / r.maxLife;
    const float progress = 1 - remaining;
    const float radius = r.maxRadius * (1 - std::pow(1 - progress, 3.0f));
    DrawRing({r.x, r.y}, std::max(0.0f, radius - 0.75f), radius + 0.75f, 0, 360, 48, Fade(r.color, remaining * 0.5f));
  }
  for (const Spark& s : sparks) {
    const float remaining = static_cast<float>(s.life) / s.maxLife;
    const float size = s.size * (0.4f + 0.6f * remaining);
    DrawRectangleRec({s.x - size / 2, s.y - size / 2, size, size}, Fade(s.color, std::sqrt(remaining)));
  }
  EndBlendMode();
}

// --- starfield ---------------------------------------------------------------

Starfield::Starfield() {
  const int n = static_cast<int>(std::lround(config::view::width * config::view::height * config::stars::density));
  for (int i = 0; i < n; ++i) stars.push_back(createStar(random01() * config::view::height));
}

Starfield::Star Starfield::createStar(float y) {
  using namespace config::stars;
  const float depth = random01();
  return {random01() * config::view::width, y, depth, 0.6f + depth * 1.4f, minSpeed + depth * (maxSpeed - minSpeed),
          random01() * config::pi * 2};
}

void Starfield::update() {
  for (Star& s : stars) {
    s.y += s.speed;
    s.phase += config::stars::twinkleSpeed;
    if (s.y > config::view::height) s = createStar(0);
  }
}

void Starfield::draw(float unitsPerPixel) const {
  for (const Star& s : stars) {
    const float twinkle = 0.75f + 0.25f * std::sin(s.phase);
    const float brightness = (0.3f + 0.5f * s.depth) * twinkle;
    // at least one pixel, so small windows don't lose the faint stars
    const float size = std::max(unitsPerPixel, s.size);
    DrawRectangleRec({s.x, s.y, size, size}, Fade(WHITE, brightness));
  }
}
