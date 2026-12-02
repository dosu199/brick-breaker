#pragma once

#include <algorithm>
#include <array>
#include <functional>
#include <optional>
#include <random>
#include <string>
#include <vector>

#include "ball.h"
#include "debris.h"
#include "bricks.h"
#include "paddle.h"
#include "particles.h"
#include "powerup.h"
#include "relics.h"

// Upgrade is the relic pick screen between levels.
enum class GameState { Ready, Playing, Upgrade, Won, Lost };

// Port of src/game.ts: levels, lives, score, spin, power-ups, relics, combos
// and the ball loop.
struct Game {
  Paddle paddle;
  Bricks bricks{config::levels::maps[0]};
  // The first ball is the main one; Splitter adds more.
  std::vector<Ball> balls;
  GameState state = GameState::Ready;
  int level = 0;
  int score = 0;
  int lives = config::lives;
  float ballSpeed = config::ball::speed;
  int tick = 0;  // ticks since the game started, for effects that fade out

  Relics relics;
  // Brick hits since the ball last touched the paddle.
  int combo = 0;
  int bestCombo = 0;
  std::optional<double> comboPopAt;  // when the multiplier last went up, in ms
  int splitProgress = 0;             // bricks broken towards the next Splitter split

  // The relic cards on the upgrade screen.
  std::vector<const Relic*> offers;
  double upgradeShownAt = 0;
  float pointerX = config::view::width / 2;  // where the mouse is, for picking a card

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
  // Base chance that a broken brick drops a power-up, before relics; tests set it to 0 or 1.
  float dropChance = config::powerUps::dropChance;

  Particles particles;
  Starfield starfield;
  // Bricks broken this tick, for the debris; cleared at the start of each tick.
  struct Broken {
    Rectangle box;
    Color color;
  };
  std::vector<Broken> broken;
  // At game over, every brick that was left, for the debris to bring down.
  // Also cleared at the start of each tick.
  std::vector<Debris::Piece> collapsed;

  // --- effects with no browser version (config::juice) ---
  // True while the level's bricks are still dropping into place.
  bool introRunning = false;
  // Screen shake "trauma", 0 to 1; it wears off a little every tick.
  float shake = 0;
  // The "×n" label cracking apart after the combo reset.
  struct ComboBreak {
    std::string label;
    int at;  // tick it broke
    struct Piece {
      int col, row;
      float x, y;  // offset from where the piece started, in game units
      float dx, dy, angle, spin;
    };
    std::vector<Piece> pieces;
  };
  std::optional<ComboBreak> comboBreak;

  std::mt19937 rng{std::random_device{}()};
  // Tests set this to make chance rolls predictable; otherwise `rng` is used.
  std::function<float()> fixedRandom;

  Game() { reset(); }

  // Game time in ms, so durations read like the browser version's.
  double nowMs() const { return tick * 1000.0 / 60.0; }
  float barrierY() const { return config::view::height - config::barrier::offset; }

  void collectPowerUp(PowerUpKind kind, double now);
  bool isActive(PowerUpKind kind, double now) const;
  // Sets the paddle, balls, magnet and barrier from the power-ups and relics active at `now`.
  void applyEffects(double now);
  // Moves falling power-ups (the magnet pulls them) and collects those the paddle catches.
  void updatePowerUps(double now);

  void reset();
  void startLevel(int index);
  bool isLastLevel() const { return level == static_cast<int>(config::levels::maps.size()) - 1; }

  // One 60 Hz tick. `launch` is true when the player clicked this tick;
  // `choice` is a card picked with a number key (0 is the first), or -1.
  void update(PointerInput& input, bool launch, int choice = -1);
  // Moves balls[index] through one tick, in small steps, hitting what it meets.
  void moveBall(size_t index);
  // A spinning ball that hits a brick explodes where it is and hits every
  // other live brick inside the blast. `strength` (0 to 1) is the spin the
  // ball had when it hit, before the bounce weakened it.
  std::vector<BrickHit> spinBlast(const Ball& ball, const std::vector<BrickHit>& hits, float strength);
  // Scores the hits, builds the combo, drops power-ups and runs the relics
  // that trigger on broken bricks. `ball` is the ball that hit them (the
  // first ball when null), for Splitter.
  void handleBrickHits(const std::vector<BrickHit>& hits, const Ball* ball = nullptr);

  float comboMultiplier() const { return comboMultiplier(combo); }
  static float comboMultiplier(int hits);

  // --- relics ---
  void pickRelic(int index);
  // Adds lives; Glass Cannon caps them at 1.
  void gainLives(int count);
  struct Card {
    const Relic* relic;
    Rectangle box;
  };
  struct CardLayout {
    float scale;
    std::vector<Card> cards;
  };
  CardLayout cardLayout() const;
  // The card under the mouse is the one a click picks.
  int hoveredCard() const;

  void addShake(float amount) { shake = std::min(1.0f, shake + amount); }
  // How far to move the field this frame for the screen shake, in game units.
  Vector2 shakeOffset() const;

  // Draws anything that has to be drawn off screen first (the combo label
  // that's about to crack). Call it before BeginDrawing.
  void prepareDraw() const;
  // Draws the field in game units; `blend` is how far between ticks we are.
  // `debris` (optional) is drawn behind the paddle and ball.
  void drawField(float blend, float unitsPerPixel = 1, const Debris* debris = nullptr) const;
  // Draws the side panels in window pixels, beside the field's box.
  void drawPanels(Rectangle field, float uiScale, int bestScore, bool shakeOn) const;

 private:
  Ball newBall() const;
  float random01();
  void launch(double now);
  void showUpgrades(double now);
  void updateUpgrade(double now, bool launch, int choice);
  void addCombo();
  void splitBall(const Ball* ball);
  std::vector<BrickHit> explode(Brick& brick);
  void loseLife();
  void startIntro();
  void updateIntro();
  void finishIntro();
  // The combo resets; a multiplier above x1 cracks apart on screen.
  void breakCombo();
  void updateComboBreak();
  void collapseBricks();

  void drawBarrier() const;
  void drawComboBreak() const;
  void drawCombo() const;
  void drawSpinReadout() const;
  void drawBlasts() const;
  void drawUpgrades() const;
  void drawCard(const Card& card, int index, bool hovered, float scale) const;
  void drawMessage(const char* title, const char* subtitle, Color glow) const;
};
