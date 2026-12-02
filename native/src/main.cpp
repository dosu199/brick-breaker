#include <algorithm>

#include "config.h"
#include "draw.h"
#include "game.h"
#include "storage.h"
#include "raylib.h"
#include "sprites.h"

#ifdef __EMSCRIPTEN__
#include <emscripten/emscripten.h>
#endif

namespace {

// Where the play field sits on screen and how much it is scaled. Like main.ts:
// the field gets the window minus the gutters and a minimum width for each
// side panel, keeps its 800x960 shape, and is centred.
struct FieldFit {
  Rectangle screen;  // the field's box in window pixels
  float scale;       // window pixels per game unit
};

FieldFit fitField(float windowWidth, float windowHeight) {
  using namespace config;
  const float availableW = windowWidth - 4 * layout::gutter - 2 * layout::panelMin;
  const float availableH = windowHeight - 2 * layout::gutter;
  const float scale = std::max(0.1f, std::min(availableW / view::width, availableH / view::height));
  const float w = view::width * scale;
  const float h = view::height * scale;
  return {{(windowWidth - w) / 2, (windowHeight - h) / 2, w, h}, scale};
}

// Everything the frame loop keeps between frames.
struct App {
  PointerInput input;
  Game game;
  bool mouseCaptured = false;
  bool launchRequested = false;
  int choiceRequested = -1;
  bool paused = false;
  double accumulator = 0;
  int best = 0;
  bool shakeOn = true;
  Debris debris;
};

App* app = nullptr;

void captureMouse(bool capture) {
  if (capture == app->mouseCaptured) return;
  if (capture) {
    DisableCursor();
  } else {
    EnableCursor();
  }
  app->mouseCaptured = capture;
}

void frame() {
  App& a = *app;
  Game& game = a.game;
  const FieldFit fit = fitField(static_cast<float>(GetScreenWidth()), static_cast<float>(GetScreenHeight()));
  const float unitsPerPixel = 1.0f / fit.scale;

  // --- input -------------------------------------------------------------
  // While the mouse is captured the paddle follows raw mouse movement, so
  // pushing past a wall is simply lost and moving back works at once.
  // Otherwise it follows the cursor's position over the field.
  if (a.mouseCaptured) {
    a.input.mouseX = std::clamp(a.input.mouseX + GetMouseDelta().x * unitsPerPixel, 0.0f, config::view::width);
  } else {
    a.input.mouseX = (GetMouseX() - fit.screen.x) * unitsPerPixel;
  }

  // Clicking the field launches the ball (or picks a card) and captures the
  // mouse; Esc releases it.
  if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && (a.mouseCaptured || CheckCollisionPointRec(GetMousePosition(), fit.screen))) {
    if (a.paused) {
      a.paused = false;  // a click resumes, without also launching
    } else {
      a.launchRequested = true;
    }
    captureMouse(true);
  }
  if (IsKeyPressed(KEY_ESCAPE)) captureMouse(false);
  // The browser lets go of the mouse on its own when Esc is pressed.
  if (a.mouseCaptured && !IsCursorHidden()) a.mouseCaptured = false;
  for (int key = KEY_ONE; key <= KEY_NINE; ++key) {
    if (IsKeyPressed(key)) a.choiceRequested = key - KEY_ONE;
  }
#ifdef __EMSCRIPTEN__
  if (IsKeyPressed(KEY_F)) ToggleFullscreen();
#else
  if (IsKeyPressed(KEY_F)) ToggleBorderlessWindowed();
#endif
  if (IsKeyPressed(KEY_P)) a.paused = !a.paused;
  if (IsKeyPressed(KEY_S)) {
    a.shakeOn = !a.shakeOn;
    storage::save("shake", a.shakeOn ? 1 : 0);
  }
#ifndef __EMSCRIPTEN__
  // Switching to another window pauses a game in progress.
  if (!IsWindowFocused() && game.state == GameState::Playing) a.paused = true;
#endif

  // --- update in fixed 60 Hz ticks -----------------------------------------
  if (a.paused) {
    a.accumulator = 0;
    a.launchRequested = false;
    a.choiceRequested = -1;
  } else {
    a.accumulator += std::min(static_cast<double>(GetFrameTime()), 0.25);
    while (a.accumulator >= config::stepSeconds) {
      const GameState before = game.state;
      game.update(a.input, a.launchRequested, a.choiceRequested);
      // A new game starts with a clean field: the last one's wreckage goes.
      if ((before == GameState::Lost || before == GameState::Won) && game.state == GameState::Ready) a.debris.clear();
      for (const Game::Broken& b : game.broken) a.debris.shatter(b.box, b.color);
      a.debris.collapse(game.collapsed);
      a.debris.update({game.paddle.x, game.paddle.y(), game.paddle.width, game.paddle.height});
      a.launchRequested = false;
      a.choiceRequested = -1;
      a.accumulator -= config::stepSeconds;
    }
  }
  if (game.score > a.best) {
    a.best = game.score;
    if (game.state == GameState::Won || game.state == GameState::Lost || game.state == GameState::Upgrade) {
      storage::save("best", a.best);
    }
  }
  const float blend = a.paused ? 1.0f : static_cast<float>(a.accumulator / config::stepSeconds);

  // --- draw --------------------------------------------------------------
  game.prepareDraw();  // off-screen drawing has to happen before BeginDrawing
  BeginDrawing();
  ClearBackground(config::layout::background);

  // Draw in game units through a camera, so everything is drawn at the
  // window's own resolution: same field on every screen, just sharper.
  Camera2D camera{};
  camera.offset = {fit.screen.x, fit.screen.y};
  if (a.shakeOn && !a.paused) {
    const Vector2 shake = game.shakeOffset();
    camera.offset.x += shake.x * fit.scale;
    camera.offset.y += shake.y * fit.scale;
  }
  camera.zoom = fit.scale;

  BeginScissorMode(static_cast<int>(fit.screen.x), static_cast<int>(fit.screen.y),
                   static_cast<int>(fit.screen.width), static_cast<int>(fit.screen.height));
  BeginMode2D(camera);
  game.drawField(blend, unitsPerPixel, &a.debris);
  if (a.paused) {
    DrawRectangle(0, 0, static_cast<int>(config::view::width), static_cast<int>(config::view::height), {2, 3, 10, 150});
    draw::glowText("PAUSED", config::view::width / 2, config::view::height / 2 - 40, 44, config::layout::title,
                   config::layout::accent, 20);
    draw::textCentered("Press P or click to resume", config::view::width / 2, config::view::height / 2 + 16, 16,
                       config::layout::subtle);
  }
  EndMode2D();
  EndScissorMode();

  DrawRectangleLinesEx(fit.screen, 1, config::layout::fieldBorder);
  game.drawPanels(fit.screen, GetScreenHeight() / 1000.0f, a.best, a.shakeOn);
  EndDrawing();
}

}  // namespace

int main() {
  SetConfigFlags(FLAG_WINDOW_RESIZABLE | FLAG_VSYNC_HINT | FLAG_MSAA_4X_HINT);
  InitWindow(1280, 720, "Brick Breaker");
  SetWindowMinSize(640, 480);

#ifndef __EMSCRIPTEN__
  // Start at 80% of the monitor's height and centred, so the whole field is
  // visible whatever the screen size.
  {
    const int monitor = GetCurrentMonitor();
    const int monitorW = GetMonitorWidth(monitor);
    const int monitorH = GetMonitorHeight(monitor);
    const int h = monitorH * 8 / 10;
    const int w = std::min(monitorW * 9 / 10, h * 3 / 2);
    SetWindowSize(w, h);
    SetWindowPosition((monitorW - w) / 2, (monitorH - h) / 2);
  }
#else
  // Fill the browser window; raylib follows it when it's resized.
  SetWindowSize(EM_ASM_INT({ return window.innerWidth; }), EM_ASM_INT({ return window.innerHeight; }));
#endif
  SetExitKey(KEY_NULL);  // Esc releases the mouse, like in the browser
  draw::loadFonts();
  sprites::load();

  App state;
  state.best = storage::load("best", 0);
  state.shakeOn = storage::load("shake", 1) != 0;
  app = &state;

#ifdef __EMSCRIPTEN__
  emscripten_set_main_loop(frame, 0, 1);
#else
  while (!WindowShouldClose()) frame();
  if (state.best > 0) storage::save("best", state.best);
#endif

  sprites::unload();
  draw::unloadFonts();
  CloseWindow();
  return 0;
}
