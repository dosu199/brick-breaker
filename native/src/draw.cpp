#include "draw.h"

#include <algorithm>

namespace draw {

namespace {

constexpr int glowLayers = 6;

Font regular{};
Font bold{};
bool loaded = false;

// raylib wants roundness as a share of the shorter side, not a radius.
float roundness(Rectangle r, float radius) {
  const float shorter = std::min(r.width, r.height);
  return shorter > 0 ? std::clamp(2 * radius / shorter, 0.0f, 1.0f) : 0;
}

Font loadOr(const char* path) {
  if (!FileExists(path)) return GetFontDefault();
  Font f = LoadFontEx(path, 96, nullptr, 0);
  GenTextureMipmaps(&f.texture);
  SetTextureFilter(f.texture, TEXTURE_FILTER_TRILINEAR);
  return f;
}

}  // namespace

void glowRect(Rectangle r, float radius, Color fill, Color glow, float blur) {
  for (int i = glowLayers; i >= 1; --i) {
    const float grow = blur * i / glowLayers;
    const Rectangle g = {r.x - grow, r.y - grow, r.width + 2 * grow, r.height + 2 * grow};
    DrawRectangleRounded(g, roundness(g, radius + grow), 12, Fade(glow, 0.06f));
  }
  DrawRectangleRounded(r, roundness(r, radius), 12, fill);
}

void glowCircle(Vector2 center, float radius, Color fill, Color glow, float blur) {
  for (int i = glowLayers; i >= 1; --i) {
    DrawCircleV(center, radius + blur * i / glowLayers, Fade(glow, 0.07f));
  }
  DrawCircleV(center, radius, fill);
}

void loadFonts() {
  regular = loadOr("C:/Windows/Fonts/segoeui.ttf");
  bold = loadOr("C:/Windows/Fonts/segoeuib.ttf");
  loaded = true;
}

void unloadFonts() {
  if (!loaded) return;
  if (regular.texture.id != GetFontDefault().texture.id) UnloadFont(regular);
  if (bold.texture.id != GetFontDefault().texture.id) UnloadFont(bold);
  loaded = false;
}

const Font& font(bool isBold) { return isBold ? bold : regular; }

void text(const char* s, float x, float y, float size, Color color, bool isBold) {
  DrawTextEx(font(isBold), s, {x, y}, size, 0, color);
}

void textCentered(const char* s, float x, float y, float size, Color color, bool isBold) {
  const Vector2 m = MeasureTextEx(font(isBold), s, size, 0);
  text(s, x - m.x / 2, y, size, color, isBold);
}

void textRight(const char* s, float x, float y, float size, Color color, bool isBold) {
  const Vector2 m = MeasureTextEx(font(isBold), s, size, 0);
  text(s, x - m.x, y, size, color, isBold);
}

}  // namespace draw
