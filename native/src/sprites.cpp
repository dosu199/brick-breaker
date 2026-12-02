#include "sprites.h"

#include <array>
#include <string>

namespace sprites {

namespace {

constexpr std::array<const char*, 7> files = {
    "ball.png", "ball-fire.png", "brick.png", "brick-armor.png", "brick-crack-1.png", "brick-crack-2.png", "paddle.png",
};
// In PowerUpKind order.
constexpr std::array<const char*, config::powerUpKindCount> powerUpFiles = {
    "pu-expand.png", "pu-slow.png",     "pu-shrink.png",  "pu-fast.png",      "pu-magnet.png",
    "pu-reverse.png", "pu-fireball.png", "pu-barrier.png", "pu-extraLife.png",
};

std::array<Texture2D, files.size()> textures{};
std::array<Texture2D, powerUpFiles.size()> powerUpTextures{};

// The assets folder sits next to the game; when run from the source tree
// it's found relative to the working directory instead.
std::string folder() {
  const std::string besideExe = std::string(GetApplicationDirectory()) + "assets/";
  if (DirectoryExists(besideExe.c_str())) return besideExe;
  return "assets/";
}

Texture2D loadOne(const std::string& path) {
  if (!FileExists(path.c_str())) return {};
  Texture2D t = LoadTexture(path.c_str());
  if (t.id == 0) return t;
#ifdef __EMSCRIPTEN__
  // WebGL 1 can't mipmap textures that aren't a power of two in size.
  SetTextureFilter(t, TEXTURE_FILTER_BILINEAR);
#else
  // The sprites are drawn smaller than they are, so mipmaps keep them smooth.
  GenTextureMipmaps(&t);
  SetTextureFilter(t, TEXTURE_FILTER_TRILINEAR);
#endif
  return t;
}

const Texture2D* orNull(const Texture2D& t) { return t.id != 0 ? &t : nullptr; }

}  // namespace

std::string assetPath(const char* name) { return folder() + name; }

void load() {
  const std::string dir = folder();
  for (size_t i = 0; i < files.size(); ++i) textures[i] = loadOne(dir + files[i]);
  for (size_t i = 0; i < powerUpFiles.size(); ++i) powerUpTextures[i] = loadOne(dir + powerUpFiles[i]);
}

void unload() {
  for (Texture2D& t : textures) {
    if (t.id != 0) UnloadTexture(t);
    t = {};
  }
  for (Texture2D& t : powerUpTextures) {
    if (t.id != 0) UnloadTexture(t);
    t = {};
  }
}

const Texture2D* get(Id id) {
  if (id == Id::PowerUp) return nullptr;  // use powerUp(kind)
  return orNull(textures[static_cast<size_t>(id)]);
}

const Texture2D* powerUp(PowerUpKind kind) { return orNull(powerUpTextures[static_cast<size_t>(kind)]); }

void draw(const Texture2D& texture, Rectangle dest, Color tint) {
  drawPart(texture, {0, 0, static_cast<float>(texture.width), static_cast<float>(texture.height)}, dest, tint);
}

void drawPart(const Texture2D& texture, Rectangle source, Rectangle dest, Color tint) {
  DrawTexturePro(texture, source, dest, {0, 0}, 0, tint);
}

}  // namespace sprites
