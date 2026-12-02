#include <algorithm>

#include "config.h"
#include "draw.h"
#include "game.h"
#include "raylib.h"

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

}  // namespace

int main() {
  SetConfigFlags(FLAG_WINDOW_RESIZABLE | FLAG_VSYNC_HINT | FLAG_MSAA_4X_HINT);
  InitWindow(1280, 720, "Brick Breaker");
  SetWindowMinSize(640, 480);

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
  SetExitKey(KEY_NULL);  // Esc releases the mouse, like in the browser
  draw::loadFonts();

  PointerInput input;
  Game game;
  bool mouseCaptured = false;
  bool launchRequested = false;
  double accumulator = 0;

  while (!WindowShouldClose()) {
    const FieldFit fit = fitField(static_cast<float>(GetScreenWidth()), static_cast<float>(GetScreenHeight()));
    const float unitsPerPixel = 1.0f / fit.scale;

    // --- input -----------------------------------------------------------
    // While the mouse is captured the paddle follows raw mouse movement, so
    // pushing past a wall is simply lost and moving back works at once.
    // Otherwise it follows the cursor's position over the field.
    if (mouseCaptured) {
      input.mouseX = std::clamp(input.mouseX + GetMouseDelta().x * unitsPerPixel, 0.0f, config::view::width);
    } else {
      input.mouseX = (GetMouseX() - fit.screen.x) * unitsPerPixel;
    }

    // Clicking the field launches the ball and captures the mouse; Esc releases it.
    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) && (mouseCaptured || CheckCollisionPointRec(GetMousePosition(), fit.screen))) {
      launchRequested = true;
      if (!mouseCaptured) {
        DisableCursor();
        mouseCaptured = true;
      }
    }
    if (IsKeyPressed(KEY_ESCAPE) && mouseCaptured) {
      EnableCursor();
      mouseCaptured = false;
    }
    if (IsKeyPressed(KEY_F)) ToggleBorderlessWindowed();

    // --- update in fixed 60 Hz ticks ---------------------------------------
    accumulator += std::min(static_cast<double>(GetFrameTime()), 0.25);
    while (accumulator >= config::stepSeconds) {
      game.update(input, launchRequested);
      launchRequested = false;
      accumulator -= config::stepSeconds;
    }
    const float blend = static_cast<float>(accumulator / config::stepSeconds);

    // --- draw --------------------------------------------------------------
    BeginDrawing();
    ClearBackground(config::layout::background);

    // Draw in game units through a camera, so everything is drawn at the
    // window's own resolution: same field on every screen, just sharper.
    Camera2D camera{};
    camera.offset = {fit.screen.x, fit.screen.y};
    camera.zoom = fit.scale;

    BeginScissorMode(static_cast<int>(fit.screen.x), static_cast<int>(fit.screen.y),
                     static_cast<int>(fit.screen.width), static_cast<int>(fit.screen.height));
    BeginMode2D(camera);
    game.drawField(blend);
    EndMode2D();
    EndScissorMode();

    DrawRectangleLinesEx(fit.screen, 1, config::layout::fieldBorder);
    game.drawPanels(fit.screen, GetScreenHeight() / 1000.0f);
    EndDrawing();
  }

  draw::unloadFonts();
  CloseWindow();
  return 0;
}
