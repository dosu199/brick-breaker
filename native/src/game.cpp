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
  state = GameState::Ready;
}

void Game::update(PointerInput& input, bool launch) {
  if (state == GameState::Won || state == GameState::Lost) {
    if (launch) reset();
    return;
  }

  paddle.update(input);

  if (state == GameState::Ready) {
    balls.front().reset(paddle);
    if (launch) state = GameState::Playing;
    return;
  }

  for (Ball& ball : balls) moveBall(ball);
  balls.erase(std::remove_if(balls.begin(), balls.end(), [](const Ball& b) { return b.isBelowScreen(); }),
              balls.end());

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
  const int steps = std::max(1, static_cast<int>(std::ceil(ball.distancePerTick() / ball.radius)));
  for (int i = 0; i < steps; ++i) {
    ball.update(1.0f / steps);
    collision::ballPaddle(ball, paddle);
    handleBrickHits(collision::ballBricks(ball, bricks));
    if (ball.isBelowScreen()) return;
  }
}

void Game::handleBrickHits(const std::vector<BrickHit>& hits) {
  for (const BrickHit& hit : hits) score += config::bricks::points * hit.damage;
}

void Game::loseLife() {
  --lives;
  balls.assign(1, newBall());
  state = lives > 0 ? GameState::Ready : GameState::Lost;
}

void Game::drawField(float blend) const {
  bricks.draw();
  paddle.draw();
  for (const Ball& ball : balls) ball.draw(state == GameState::Playing ? blend : 1);

  if (state == GameState::Won) {
    drawMessage("MISSION COMPLETE", "Click to play again", config::layout::accent);
  } else if (state == GameState::Lost) {
    drawMessage("GAME OVER", "Click to play again", config::bricks::colors[0]);
  } else if (state == GameState::Ready) {
    draw::textCentered("Click to launch", config::view::width / 2, config::view::height * 0.62f, 20,
                       config::layout::subtle);
  }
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
