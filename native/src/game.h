#pragma once

#include <vector>

#include "ball.h"
#include "bricks.h"
#include "paddle.h"

enum class GameState { Ready, Playing, Won, Lost };

// Port of the core of src/game.ts: levels, lives, score and the ball loop.
// Power-ups, relics, combos and spin come in later steps.
struct Game {
  Paddle paddle;
  Bricks bricks{config::levels::maps[0]};
  std::vector<Ball> balls;
  GameState state = GameState::Ready;
  int level = 0;
  int score = 0;
  int lives = config::lives;
  float ballSpeed = config::ball::speed;

  Game() { reset(); }

  void reset();
  void startLevel(int index);
  bool isLastLevel() const { return level == static_cast<int>(config::levels::maps.size()) - 1; }

  // One 60 Hz tick. `launch` is true when the player clicked this tick.
  void update(PointerInput& input, bool launch);
  // Draws the field in game units; `blend` is how far between ticks we are.
  void drawField(float blend) const;
  // Draws the side panels in window pixels, beside the field's box.
  void drawPanels(Rectangle field, float uiScale) const;

 private:
  Ball newBall() const;
  void moveBall(Ball& ball);
  void handleBrickHits(const std::vector<BrickHit>& hits);
  void loseLife();
  void drawMessage(const char* title, const char* subtitle, Color glow) const;
};
