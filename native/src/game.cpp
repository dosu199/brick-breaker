#include "game.h"

#include <algorithm>
#include <cmath>

#include "collision.h"
#include "draw.h"

void Game::reset() {
  paddle = Paddle();
  score = 0;
  lives = config::lives;
  startLevel(0);
}

Ball Game::newBall() const {
  Ball ball;
  ball.speed = ballSpeed;
  return ball;
}

void Game::startLevel(int index) {
  level = index;
  bricks = Bricks(config::levels::maps[index]);
  ballSpeed = config::ball::speed * (1 + config::levels::speedIncrease * index);
  balls.assign(1, newBall());
  spinHit.reset();
  blasts.clear();
  powerUps.clear();
  effectsUntil.fill(0);
  state = GameState::Ready;
}

void Game::update(PointerInput& input, bool launch) {
  ++tick;
  const double now = nowMs();
  blasts.erase(std::remove_if(blasts.begin(), blasts.end(),
                              [&](const Blast& b) { return tick - b.at > config::spin::blast::ringTicks; }),
               blasts.end());

  if (state == GameState::Won || state == GameState::Lost) {
    if (launch) reset();
    return;
  }

  applyEffects(now);
  paddle.update(input);

  if (state == GameState::Ready) {
    balls.front().reset(paddle);
    if (launch) state = GameState::Playing;
    return;
  }

  for (Ball& ball : balls) moveBall(ball);
  balls.erase(std::remove_if(balls.begin(), balls.end(), [](const Ball& b) { return b.isBelowScreen(); }),
              balls.end());
  updatePowerUps(now);

  if (balls.empty()) {
    loseLife();
  } else if (bricks.remaining() == 0) {
    // Relic picks between levels come later; for now go straight on.
    if (isLastLevel()) {
      state = GameState::Won;
    } else {
      startLevel(level + 1);
    }
  }
}

// The ball moves in small steps, no longer than its radius, so a fast ball
// can't pass through a brick or the paddle between two ticks.
void Game::moveBall(Ball& ball) {
  ball.startTick();
  ball.recordTrail();
  const int steps = std::max(1, static_cast<int>(std::ceil(ball.distancePerTick() / ball.radius)));
  for (int i = 0; i < steps; ++i) {
    ball.update(1.0f / steps);
    if (collision::ballPaddle(ball, paddle)) {  // also sets the spin
      spinHit = SpinHit{ball.spinStrength(), std::abs(paddle.velocity), ball.x, tick};
    }
    if (barrierRemaining > 0) collision::ballBarrier(ball, barrierY());
    const float strength = ball.spinStrength();  // before the bounce weakens it
    std::vector<BrickHit> hits = collision::ballBricks(ball, bricks);
    const std::vector<BrickHit> blasted = spinBlast(ball, hits, strength);
    hits.insert(hits.end(), blasted.begin(), blasted.end());
    handleBrickHits(hits);
    if (ball.isBelowScreen()) return;
  }
}

std::vector<BrickHit> Game::spinBlast(const Ball& ball, const std::vector<BrickHit>& hits, float strength) {
  using namespace config::spin::blast;
  std::vector<BrickHit> caught;
  if (hits.empty() || strength < minStrength) return caught;

  const float radius = maxRadius * strength;
  blasts.push_back({ball.x, ball.y, radius, strength, tick});
  for (auto& row : bricks.grid) {
    for (auto& cell : row) {
      if (!cell || !cell->alive) continue;
      Brick& brick = *cell;
      const bool struck = std::any_of(hits.begin(), hits.end(), [&](const BrickHit& h) { return h.brick == &brick; });
      if (struck) continue;
      if (!collision::circleRect(ball.x, ball.y, radius, {brick.x, brick.y, brick.width, brick.height}).hit) continue;
      const int dealt = brick.hit(damage);
      caught.push_back({&brick, dealt, !brick.alive});
    }
  }
  return caught;
}

void Game::handleBrickHits(const std::vector<BrickHit>& hits) {
  for (const BrickHit& hit : hits) {
    score += config::bricks::points * hit.damage;
    if (!hit.destroyed) continue;
    if (random01() < dropChance) {
      PowerUp p;
      p.x = hit.brick->x + hit.brick->width / 2;
      p.y = hit.brick->y + hit.brick->height / 2;
      p.kind = PowerUp::pickType(random01());
      powerUps.push_back(p);
    }
  }
}

float Game::random01() { return std::uniform_real_distribution<float>(0.0f, 1.0f)(rng); }

void Game::updatePowerUps(double now) {
  const float paddleCenter = paddle.x + paddle.width / 2;
  for (PowerUp& p : powerUps) {
    p.update();
    if (magnetActive) {
      const float pull = (paddleCenter - p.x) * config::effects::magnetPull;
      p.x += std::clamp(pull, -config::effects::magnetMaxSpeed, config::effects::magnetMaxSpeed);
    }
    if (collision::paddlePowerUp(p, paddle)) {
      p.alive = false;
      collectPowerUp(p.kind, now);
    }
  }
  powerUps.erase(std::remove_if(powerUps.begin(), powerUps.end(),
                                [](const PowerUp& p) { return !p.alive || p.isBelowScreen(); }),
                 powerUps.end());
}

// Picking up a timed power-up (again) runs it from now; they never stack.
void Game::collectPowerUp(PowerUpKind kind, double now) {
  if (kind == PowerUpKind::ExtraLife) {
    ++lives;
    return;
  }
  effectsUntil[static_cast<int>(kind)] = now + config::powerUps::typeOf(kind).durationMs;
}

bool Game::isActive(PowerUpKind kind, double now) const { return now < effectsUntil[static_cast<int>(kind)]; }

void Game::applyEffects(double now) {
  using namespace config::effects;
  using K = PowerUpKind;
  paddle.setScale((isActive(K::Expand, now) ? expandScale : 1) * (isActive(K::Shrink, now) ? shrinkScale : 1));
  const float speedScale = (isActive(K::Fast, now) ? fastScale : 1) * (isActive(K::Slow, now) ? slowScale : 1);
  for (Ball& ball : balls) {
    ball.speedScale = speedScale;
    ball.fireball = isActive(K::Fireball, now);
  }
  paddle.reversed = isActive(K::Reverse, now);
  magnetActive = isActive(K::Magnet, now);
  barrierRemaining = std::max(0.0, effectsUntil[static_cast<int>(K::Barrier)] - now);
}

void Game::loseLife() {
  --lives;
  balls.assign(1, newBall());
  powerUps.clear();
  effectsUntil.fill(0);
  state = lives > 0 ? GameState::Ready : GameState::Lost;
}

void Game::drawField(float blend) const {
  bricks.draw();
  drawBlasts();
  for (const PowerUp& p : powerUps) p.draw();
  drawBarrier();
  paddle.draw();
  for (const Ball& ball : balls) ball.draw(state == GameState::Playing ? blend : 1);

  if (state == GameState::Playing) {
    drawSpinReadout();
  } else if (state == GameState::Won) {
    drawMessage("MISSION COMPLETE", "Click to play again", config::layout::accent);
  } else if (state == GameState::Lost) {
    drawMessage("GAME OVER", "Click to play again", config::bricks::colors[0]);
  } else if (state == GameState::Ready) {
    draw::textCentered("Click to launch", config::view::width / 2, config::view::height * 0.62f, 20,
                       config::layout::subtle);
  }
}

// Shows the spin and paddle speed of the last hit for a moment, fading out.
void Game::drawSpinReadout() const {
  if (!spinHit) return;
  const float fade = 1 - static_cast<float>(tick - spinHit->at) / config::spin::readoutTicks;
  if (fade <= 0) return;

  const float x = std::clamp(spinHit->x, 60.0f, config::view::width - 60);
  const float y = paddle.y() - 58;
  draw::textCentered(TextFormat("SPIN %d%%", static_cast<int>(std::lround(spinHit->strength * 100))), x, y, 20,
                     Fade(config::spin::auraColor, fade), true);
  draw::textCentered(TextFormat("paddle speed %.1f", spinHit->paddleSpeed), x, y + 22, 12,
                     Fade(config::layout::subtle, fade), true);
}

// A glowing line just above the bottom edge. It blinks in its last two
// seconds so you can see it's about to go.
void Game::drawBarrier() const {
  if (!(barrierRemaining > 0) || (state != GameState::Playing && state != GameState::Ready)) return;
  if (barrierRemaining < config::barrier::blinkMs && static_cast<int>(barrierRemaining / 150) % 2 == 0) return;
  const float y = barrierY();
  BeginBlendMode(BLEND_ADDITIVE);
  const std::pair<float, float> layers[] = {{10.0f, 0.12f}, {5.0f, 0.25f}, {1.5f, 1.0f}};
  for (const auto& [width, alpha] : layers) {
    DrawLineEx({0, y}, {config::view::width, y}, width, Fade(config::barrier::color, alpha));
  }
  EndBlendMode();
}

// A ring that grows to the blast radius and fades, with a flash inside it.
void Game::drawBlasts() const {
  BeginBlendMode(BLEND_ADDITIVE);
  for (const Blast& b : blasts) {
    const float t = static_cast<float>(tick - b.at) / config::spin::blast::ringTicks;
    const float r = b.radius * (0.4f + 0.6f * std::sqrt(t));
    const float fade = 1 - t;
    DrawCircleV({b.x, b.y}, r, Fade(config::spin::blast::color, 0.18f * fade));
    DrawRing({b.x, b.y}, r - 2 - 3 * b.strength, r, 0, 360, 48, Fade(config::spin::blast::color, 0.9f * fade));
  }
  EndBlendMode();
}

void Game::drawMessage(const char* title, const char* subtitle, Color glow) const {
  const float cx = config::view::width / 2;
  const float cy = config::view::height / 2;
  DrawRectangle(0, 0, static_cast<int>(config::view::width), static_cast<int>(config::view::height),
                {2, 3, 10, 150});
  // a soft halo behind the title stands in for the canvas text glow
  for (int i = 6; i >= 1; --i) {
    const float grow = static_cast<float>(i);
    draw::textCentered(title, cx, cy - 40 - grow * 0.5f, 48 + grow, Fade(glow, 0.05f), true);
  }
  draw::textCentered(title, cx, cy - 40, 48, config::layout::title, true);
  draw::textCentered(subtitle, cx, cy + 20, 18, config::layout::subtle);
}

// Score and level on the left of the field, lives on the right, like the
// HTML panels.
void Game::drawPanels(Rectangle field, float uiScale) const {
  using namespace config::layout;
  const float size = std::max(13.0f, 22 * uiScale);
  const float label = size * 0.75f;
  const float leftEdge = field.x - gutter;
  const float rightEdge = field.x + field.width + gutter;
  float y = field.y + gutter;

  const auto& map = config::levels::maps[level];
  draw::textRight("SCORE", leftEdge, y, label, muted, true);
  draw::textRight(TextFormat("%d", score), leftEdge, y + label * 1.3f, size * 2, text, true);
  y += size * 4.5f;
  draw::textRight("LEVEL", leftEdge, y, label, muted, true);
  draw::textRight(TextFormat("%d / %d", level + 1, static_cast<int>(config::levels::maps.size())), leftEdge,
                  y + label * 1.3f, size * 1.4f, text, true);
  draw::textRight(TextFormat("%.*s", static_cast<int>(map.name.size()), map.name.data()), leftEdge,
                  y + label * 1.3f + size * 1.6f, size, accent);

  y = field.y + gutter;
  draw::text("LIVES", rightEdge, y, label, muted, true);
  for (int i = 0; i < lives; ++i) {
    const float r = size * 0.4f;
    DrawCircleV({rightEdge + r + i * r * 2.8f, y + label * 1.3f + r + 4}, r, config::bricks::colors[0]);
  }
  draw::text("F  fullscreen", rightEdge, field.y + field.height - gutter - label, label, muted);
}
