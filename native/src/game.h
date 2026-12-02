#pragma once

#include <array>
#include <optional>
#include <random>
#include <vector>

#include "ball.h"
#include "bricks.h"
#include "paddle.h"
#include "powerup.h"

enum class GameState { Ready, Playing, Won, Lost };

// Port of the core of src/game.ts: levels, lives, score, spin, power-ups and
// the ball loop. Relics and combos come in later steps.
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

  std::vector<PowerUp> powerUps;
  // When each timed power-up wears off, in ms of game time.
  std::array<double, config::powerUpKindCount> effectsUntil{};
  bool magnetActive = false;
  double barrierRemaining = 0;  // ms
  // Chance that a broken brick drops a power-up; tests set it to 0 or 1.
  float dropChance = config::powerUps::dropChance;
  std::mt19937 rng{std::random_device{}()};

  Game() { reset(); }

  // Game time in ms, so durations read like the browser version's.
  double nowMs() const { return tick * 1000.0 / 60.0; }
  float barrierY() const { return config::view::height - config::barrier::offset; }

  void collectPowerUp(PowerUpKind kind, double now);
  bool isActive(PowerUpKind kind, double now) const;
  // Sets the paddle, balls, magnet and barrier from the power-ups active at `now`.
  void applyEffects(double now);
  // Moves falling power-ups (the magnet pulls them) and collects those the paddle catches.
  void updatePowerUps(double now);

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

  void handleBrickHits(const std::vector<BrickHit>& hits);

 private:
  Ball newBall() const;
  float random01();
  void loseLife();
  void drawBarrier() const;
  void drawSpinReadout() const;
  void drawBlasts() const;
  void drawMessage(const char* title, const char* subtitle, Color glow) const;
};
