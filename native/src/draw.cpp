#include "draw.h"

#include <algorithm>
#include <cstring>

#include "sprites.h"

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
  // ASCII plus the few symbols the UI uses: · × –
  std::vector<int> codepoints;
  for (int c = 32; c < 127; ++c) codepoints.push_back(c);
  for (int c : {0xB7, 0xD7, 0x2013}) codepoints.push_back(c);
  // Built by hand rather than with LoadFontEx: its atlas is sized too tight
  // for the bold face, and the last glyphs got dropped. Skyline packing (1)
  // fits them all.
  constexpr int size = 96;
  int dataSize = 0;
  unsigned char* data = LoadFileData(path, &dataSize);
  Font f{};
  f.baseSize = size;
  f.glyphCount = static_cast<int>(codepoints.size());
  f.glyphPadding = 4;
  f.glyphs = LoadFontData(data, dataSize, size, codepoints.data(), f.glyphCount, FONT_DEFAULT);
  UnloadFileData(data);
  if (!f.glyphs) return GetFontDefault();
  Image atlas = GenImageFontAtlas(f.glyphs, &f.recs, f.glyphCount, size, f.glyphPadding, 1);
  f.texture = LoadTextureFromImage(atlas);
  UnloadImage(atlas);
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
  // Segoe UI, like the browser version on Windows; elsewhere (and in the web
  // build) the bundled Inter.
  const bool segoe = FileExists("C:/Windows/Fonts/segoeui.ttf");
  regular = loadOr(segoe ? "C:/Windows/Fonts/segoeui.ttf" : sprites::assetPath("fonts/Inter-Regular.ttf").c_str());
  bold = loadOr(segoe ? "C:/Windows/Fonts/segoeuib.ttf" : sprites::assetPath("fonts/Inter-Bold.ttf").c_str());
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

Vector2 measure(const char* s, float size, bool isBold) { return MeasureTextEx(font(isBold), s, size, 0); }

std::vector<std::string> wrap(const char* s, float maxWidth, float size, bool isBold) {
  std::vector<std::string> lines;
  std::string line;
  const char* p = s;
  while (*p) {
    const char* end = std::strchr(p, ' ');
    const std::string word = end ? std::string(p, end) : std::string(p);
    const std::string candidate = line.empty() ? word : line + " " + word;
    if (!line.empty() && measure(candidate.c_str(), size, isBold).x > maxWidth) {
      lines.push_back(line);
      line = word;
    } else {
      line = candidate;
    }
    if (!end) break;
    p = end + 1;
  }
  if (!line.empty()) lines.push_back(line);
  return lines;
}

void glowText(const char* s, float x, float y, float size, Color color, Color glow, float blur, bool isBold) {
  const int layers = std::max(1, static_cast<int>(blur / 3));
  for (int i = layers; i >= 1; --i) {
    const float grow = static_cast<float>(i) * blur / layers / 3;
    textCentered(s, x, y - grow / 2, size + grow, Fade(glow, 0.05f), isBold);
  }
  textCentered(s, x, y, size, color, isBold);
}

void roundedRect(Rectangle r, float radius, Color color) { DrawRectangleRounded(r, roundness(r, radius), 12, color); }

void roundedRectLines(Rectangle r, float radius, float thickness, Color color) {
  DrawRectangleRoundedLinesEx(r, roundness(r, radius), 12, thickness, color);
}

}  // namespace draw
