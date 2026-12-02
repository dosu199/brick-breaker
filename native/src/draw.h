#pragma once

#include "raylib.h"

// Small drawing helpers shared by the game objects.
namespace draw {

// A rounded rectangle with a soft glow around it: a few widening, fading
// copies behind it, standing in for the canvas shadowBlur.
void glowRect(Rectangle r, float radius, Color fill, Color glow, float blur);

// A circle with the same kind of glow.
void glowCircle(Vector2 center, float radius, Color fill, Color glow, float blur);

// The UI font: Segoe UI when it's there, raylib's built-in font otherwise.
void loadFonts();
void unloadFonts();
const Font& font(bool bold = false);

// Text centred on x, with its top at y.
void textCentered(const char* text, float x, float y, float size, Color color, bool bold = false);
// Text with its right edge at x.
void textRight(const char* text, float x, float y, float size, Color color, bool bold = false);
void text(const char* text, float x, float y, float size, Color color, bool bold = false);

}  // namespace draw
