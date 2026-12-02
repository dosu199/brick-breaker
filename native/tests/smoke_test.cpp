// Runs the game with no window: an autopilot keeps the paddle under the ball,
// and the test checks that bricks break, score goes up and levels get cleared.
#include <cstdio>
#include <cstdlib>

#include "game.h"

namespace {

int failures = 0;

void check(bool ok, const char* what) {
  std::printf("%s  %s\n", ok ? "ok  " : "FAIL", what);
  if (!ok) ++failures;
}

}  // namespace

int main() {
  Game game;
  game.rng.seed(12345);  // the same power-up drops every run
  PointerInput input;

  // Launch.
  game.update(input, true);
  check(game.state == GameState::Playing, "a click launches the ball");

  const int bricksAtStart = game.bricks.remaining();
  int ticks = 0;
  int levelsCleared = 0;
  int lastLevel = 0;
  float aim = 20;
  // About 20 minutes of play at 60 ticks a second.
  while (ticks < 60 * 60 * 20 && game.state != GameState::Won && game.state != GameState::Lost) {
    // Hit the ball at a different spot on the paddle each time, like a player
    // would; a fixed spot can lock the ball into one repeating path.
    if (!game.balls.empty()) {
      const Ball& b = game.balls.front();
      if (b.dy < 0) aim = static_cast<float>((ticks * 7919) % 80) - 40;  // pick a new spot on the way up
      const float target = b.x + aim;
      // Reverse mirrors the controls, so mirror the aim too.
      input.mouseX = game.paddle.reversed ? config::view::width - target : target;
    }
    // Launch when the ball waits; on the upgrade screen take the first relic card.
    game.update(input, game.state == GameState::Ready, game.state == GameState::Upgrade ? 0 : -1);
    if (game.level != lastLevel) {
      ++levelsCleared;
      lastLevel = game.level;
    }
    for (const Ball& b : game.balls) {
      if (b.x < 0 || b.x > config::view::width || b.y < 0) {
        check(false, "the ball stays inside the walls");
        return EXIT_FAILURE;
      }
    }
    ++ticks;
  }

  std::printf("     after %d ticks: level %d, score %d, lives %d, state %d\n", ticks, game.level + 1, game.score,
              game.lives, static_cast<int>(game.state));
  check(game.score > 0, "breaking bricks scores points");
  check(levelsCleared >= 1 || game.bricks.remaining() < bricksAtStart, "bricks get broken");
  check(levelsCleared >= 1, "the autopilot clears level 1");

  // Losing every ball costs a life.
  Game lose;
  lose.update(input, true);
  const int livesBefore = lose.lives;
  input.mouseX = 0;
  for (int i = 0; i < 60 * 30 && lose.lives == livesBefore; ++i) {
    input.mouseX = lose.balls.empty() || lose.balls.front().x > 400 ? 0.0f : config::view::width;
    lose.update(input, false);
  }
  check(lose.lives == livesBefore - 1, "a missed ball costs a life");
  check(lose.state == GameState::Ready, "after a lost life the ball waits on the paddle");

  return failures == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
