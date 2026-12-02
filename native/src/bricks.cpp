#include "bricks.h"

#include <algorithm>
#include <cmath>

#include "draw.h"
#include "sprites.h"

int Brick::hit(int damage) {
  const int dealt = std::min(damage, hitsLeft);
  hitsLeft -= dealt;
  if (hitsLeft <= 0) alive = false;
  return dealt;
}

int Brick::crackStage() const {
  const int damage = maxHits - hitsLeft;
  if (damage == 0) return 0;
  const int stages = config::bricks::crackStages;
  const float share = static_cast<float>(damage) / static_cast<float>(maxHits - 1);
  return std::min(stages, static_cast<int>(std::ceil(share * stages)));
}

void Brick::draw() const {
  if (!alive) return;
  if (dropY != 0) {  // still dropping in: draw a copy where it is now
    Brick moved = *this;
    moved.y += dropY;
    moved.dropY = 0;
    moved.draw();
    return;
  }
  const Rectangle r = {x, y, width, height};
  draw::glowRect(r, 4, color, color, config::bricks::glowBlur);

  // The glass panel sprite over the row colour, then armor and cracks.
  if (const Texture2D* panel = sprites::get(sprites::Id::Brick)) {
    sprites::draw(*panel, r);
    if (isArmored()) {
      if (const Texture2D* armor = sprites::get(sprites::Id::BrickArmor)) sprites::draw(*armor, r);
    }
    const int stage = crackStage();
    const sprites::Id cracks[] = {sprites::Id::BrickCrack1, sprites::Id::BrickCrack2};
    if (stage > 0) {
      if (const Texture2D* crack = sprites::get(cracks[stage - 1])) sprites::draw(*crack, r);
    }
    return;
  }

  // A light band across the top, like the panel sprite.
  DrawRectangleRec({x + 3, y + 2, width - 6, std::max(1.0f, height * 0.18f)}, Fade(WHITE, 0.25f));

  if (isArmored()) {
    // Rivets in the corners mark an armored brick.
    const float inset = std::min(5.0f, height * 0.3f);
    const float dot = std::max(1.2f, height * 0.08f);
    const Color rivet = {0x47, 0x55, 0x69, 255};
    DrawCircleV({x + inset, y + height / 2}, dot, rivet);
    DrawCircleV({x + width - inset, y + height / 2}, dot, rivet);
  }

  // Cracks: one jagged line for the first stage, a second for the next.
  const int stage = crackStage();
  const Color crack = {0x1e, 0x29, 0x3b, 220};
  if (stage >= 1) {
    DrawLineEx({x + width * 0.30f, y}, {x + width * 0.42f, y + height * 0.55f}, 1.5f, crack);
    DrawLineEx({x + width * 0.42f, y + height * 0.55f}, {x + width * 0.36f, y + height}, 1.5f, crack);
  }
  if (stage >= 2) {
    DrawLineEx({x + width * 0.68f, y}, {x + width * 0.58f, y + height * 0.45f}, 1.5f, crack);
    DrawLineEx({x + width * 0.58f, y + height * 0.45f}, {x + width * 0.72f, y + height}, 1.5f, crack);
  }
}

Bricks::Bricks(const config::levels::LevelMap& map) {
  rows = map.rowCount;
  for (int r = 0; r < rows; ++r) cols = std::max(cols, static_cast<int>(map.rows[r].size()));

  grid.resize(rows);
  for (int r = 0; r < rows; ++r) {
    grid[r].resize(cols);
    const std::string_view line = map.rows[r];
    for (int c = 0; c < static_cast<int>(line.size()); ++c) {
      const char cell = line[c];
      Brick b;
      if (cell == '#') {
        b.color = config::bricks::colors[r % config::bricks::colors.size()];
      } else if (cell >= '1' && cell <= '9') {
        b.color = config::bricks::armorColor;
        b.maxHits = b.hitsLeft = cell - '0';
      } else {
        continue;
      }
      b.row = r;
      b.col = c;
      grid[r][c] = b;
    }
  }
  layout();
}

void Bricks::layout() {
  using namespace config::bricks;
  const float worldWidth = config::view::width;
  const float usableWidth = worldWidth - 2 * sideMargin;
  const float gaps = static_cast<float>(cols - 1);

  float width = usableWidth / (cols + gaps * gapRatio);
  if (width * gapRatio < padding) width = (usableWidth - gaps * padding) / cols;
  brickWidth = std::min(maxWidth, width);
  gap = std::max(padding, brickWidth * gapRatio);

  const float gridWidth = cols * brickWidth + gaps * gap;
  const float left = (worldWidth - gridWidth) / 2;

  const float paddleTop = config::view::height - config::paddle::height - config::paddle::bottomMargin;
  const float maxGridHeight = paddleTop - minPaddleGap - offsetTop;
  rowHeight = std::max(minHeight, std::min(height, maxGridHeight / rows - padding));

  for (auto& row : grid) {
    for (auto& cell : row) {
      if (!cell) continue;
      cell->x = left + cell->col * (brickWidth + gap);
      cell->y = offsetTop + cell->row * (rowHeight + padding);
      cell->width = brickWidth;
      cell->height = rowHeight;
    }
  }
}

int Bricks::remaining() const {
  int count = 0;
  for (const auto& row : grid)
    for (const auto& cell : row)
      if (cell && cell->alive) ++count;
  return count;
}

// With the sprites, all bricks are drawn layer by layer (every glowing base,
// then every panel, armor plate and crack) rather than brick by brick: each
// switch between shapes and a sprite makes raylib send a separate draw call
// to the GPU, and brick by brick that was a few hundred calls a frame.
void Bricks::draw() const {
  const Texture2D* panel = sprites::get(sprites::Id::Brick);
  if (!panel) {
    for (const auto& row : grid)
      for (const auto& cell : row)
        if (cell) cell->draw();
    return;
  }
  auto eachLive = [&](auto f) {
    for (const auto& row : grid)
      for (const auto& cell : row)
        if (cell && cell->alive) f(*cell, Rectangle{cell->x, cell->y + cell->dropY, cell->width, cell->height});
  };
  eachLive([](const Brick& b, Rectangle r) { draw::glowRect(r, 4, b.color, b.color, config::bricks::glowBlur); });
  eachLive([&](const Brick&, Rectangle r) { sprites::draw(*panel, r); });
  if (const Texture2D* armor = sprites::get(sprites::Id::BrickArmor)) {
    eachLive([&](const Brick& b, Rectangle r) {
      if (b.isArmored()) sprites::draw(*armor, r);
    });
  }
  const sprites::Id cracks[] = {sprites::Id::BrickCrack1, sprites::Id::BrickCrack2};
  for (int stage = 1; stage <= config::bricks::crackStages; ++stage) {
    const Texture2D* crack = sprites::get(cracks[stage - 1]);
    if (!crack) continue;
    eachLive([&](const Brick& b, Rectangle r) {
      if (b.crackStage() == stage) sprites::draw(*crack, r);
    });
  }
}

std::vector<Brick*> Bricks::neighbors(const Brick& brick) {
  std::vector<Brick*> found;
  for (int r = brick.row - 1; r <= brick.row + 1; ++r) {
    for (int c = brick.col - 1; c <= brick.col + 1; ++c) {
      if (r < 0 || r >= rows || c < 0 || c >= cols) continue;
      auto& cell = grid[r][c];
      if (cell && cell->alive && &*cell != &brick) found.push_back(&*cell);
    }
  }
  return found;
}
