#pragma once

#include <string>

#include "config.h"

// The sprites from ../img, rendered to PNG by tools/svg-to-png.ps1 and loaded
// from the `assets` folder next to the game. Each object falls back to
// drawing shapes when its sprite isn't loaded (like the browser version
// before its images arrive), so the tests run without any files or window.
namespace sprites {

enum class Id { Ball, BallFire, Brick, BrickArmor, BrickCrack1, BrickCrack2, Paddle, PowerUp };

void load();
void unload();

// The full path of a file in the assets folder.
std::string assetPath(const char* name);

// Null when the sprite isn't loaded.
const Texture2D* get(Id id);
const Texture2D* powerUp(PowerUpKind kind);

// Draws the whole texture stretched over `dest`.
void draw(const Texture2D& texture, Rectangle dest, Color tint = WHITE);
// Draws part of the texture (in its own pixels) stretched over `dest`.
void drawPart(const Texture2D& texture, Rectangle source, Rectangle dest, Color tint = WHITE);

}  // namespace sprites
