#pragma once

#include <optional>
#include <vector>

#include "ball.h"
#include "bricks.h"
#include "paddle.h"

enum class GameState { Ready, Playing, Won, Lost };

// Port of the core of src/game.ts: levels, lives, score, spin and the ball
// loop. Power-ups, relics and combos come in later steps.
struct Game {
  Paddle paddle;
  Bricks bricks{config::levels::maps[0]};
  std::vector<Ball> balls;
  GameState state = GameState::Ready;
  int level = 0;
  int score = 0;
  int lives = config::lives;
  float ballSpeed = config::ball::speed;
  int tick = 0;  // ticks since the game started, for effects that fade out

  // The last paddle hit, shown briefly above the paddle so you can see how much spin it gave.
  struct SpinHit {
    float strength, paddleSpeed, x;
    int at;
  };
  std::optional<SpinHit> spinHit;

  // Spin blasts still showing their ring.
  struct Blast {
    float x, y, radius, strength;
    int at;
  };
  std::vector<Blast> blasts;

  Game() { reset(); }

  void reset();
  void startLevel(int index);
  bool isLastLevel() const { return level == static_cast<int>(config::levels::maps.size()) - 1; }

  // One 60 Hz tick. `launch` is true when the player clicked this tick.
  void update(PointerInput& input, bool launch);
  // Moves one ball through one tick, in small steps, hitting what it meets.
  void moveBall(Ball& ball);
  // A spinning ball that hits a brick explodes where it is and hits every
  // other live brick inside the blast. `strength` (0 to 1) is the spin the
  // ball had when it hit, before the bounce weakened it.
  std::vector<BrickHit> spinBlast(const Ball& ball, const std::vector<BrickHit>& hits, float strength);

  // Draws the field in game units; `blend` is how far between ticks we are.
  void drawField(float blend) const;
  // Draws the side panels in window pixels, beside the field's box.
  void drawPanels(Rectangle field, float uiScale) const;

 private:
  Ball newBall() const;
  void handleBrickHits(const std::vector<BrickHit>& hits);
  void loseLife();
  void drawSpinReadout() const;
  void drawBlasts() const;
  void drawMessage(const char* title, const char* subtitle, Color glow) const;
};
