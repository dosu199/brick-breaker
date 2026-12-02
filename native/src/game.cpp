#include "game.h"

#include <algorithm>
#include <climits>
#include <cmath>
#include <cstdio>
#include <deque>
#include <string>

#include "collision.h"
#include "draw.h"

namespace {
constexpr int maxLifeIcons = 5;

// Canvas text sits on its baseline; raylib's on its top. This turns a
// browser baseline y into a top y.
float topFromBaseline(float baseline, float size) { return baseline - size * 0.8f; }

// The combo label that's cracking apart, drawn large into a texture once so
// it can be cut into pieces. One at a time is enough.
constexpr float labelRenderSize = 96;
constexpr float labelPad = 16;  // room for the glow around the text
RenderTexture2D labelTexture{};
std::string labelText;
}  // namespace

void Game::reset() {
  paddle = Paddle();
  score = 0;
  lives = config::lives;
  relics = Relics();
  bestCombo = 0;
  splitProgress = 0;
  startLevel(0);
}

Ball Game::newBall() const {
  Ball ball;
  ball.speed = ballSpeed;
  return ball;
}

void Game::startLevel(int index) {
  level = index;
  bricks = Bricks(config::levels::maps[index]);
  ballSpeed = config::ball::speed * (1 + config::levels::speedIncrease * index) * (1 - relics.bonus(RelicId::Steady));
  balls.assign(1, newBall());
  combo = 0;
  spinHit.reset();
  blasts.clear();
  powerUps.clear();
  effectsUntil.fill(0);
  particles.clear();
  comboBreak.reset();
  state = GameState::Ready;
  startIntro();
}

void Game::update(PointerInput& input, bool launchPressed, int choice) {
  ++tick;
  const double now = nowMs();
  pointerX = input.mouseX;
  broken.clear();
  collapsed.clear();
  shake = std::max(0.0f, shake - config::juice::shake::decay);
  starfield.update();
  particles.update();
  updateComboBreak();
  blasts.erase(std::remove_if(blasts.begin(), blasts.end(),
                              [&](const Blast& b) { return tick - b.at > config::spin::blast::ringTicks; }),
               blasts.end());

  if (state == GameState::Won || state == GameState::Lost) {
    if (launchPressed) reset();
    return;
  }

  if (state == GameState::Upgrade) {
    paddle.update(input);
    updateUpgrade(now, launchPressed, choice);
    return;
  }

  applyEffects(now);
  paddle.update(input);

  if (state == GameState::Ready) {
    if (introRunning) updateIntro();
    balls.front().reset(paddle);
    if (launchPressed) launch(now);
    return;
  }

  // Balls split off this tick start moving next tick.
  const size_t moving = balls.size();
  for (size_t i = 0; i < moving; ++i) moveBall(i);
  balls.erase(std::remove_if(balls.begin(), balls.end(), [](const Ball& b) { return b.isBelowScreen(); }),
              balls.end());
  updatePowerUps(now);

  if (balls.empty()) {
    loseLife();
  } else if (bricks.remaining() == 0) {
    if (isLastLevel()) {
      state = GameState::Won;
    } else {
      showUpgrades(now);
    }
  }
}

// Safety Net raises the barrier on every launch.
void Game::launch(double now) {
  state = GameState::Playing;
  finishIntro();  // launching skips the rest of the level intro
  const float barrierMs = relics.bonus(RelicId::SafetyNet);
  if (barrierMs > 0) {
    double& until = effectsUntil[static_cast<int>(PowerUpKind::Barrier)];
    until = std::max(until, now + barrierMs);
    applyEffects(now);
  }
}

// --- relics --------------------------------------------------------------------

void Game::showUpgrades(double now) {
  offers = relics.offer(config::relics::choices, [this] { return random01(); });
  upgradeShownAt = now;
  powerUps.clear();
  state = GameState::Upgrade;
}

void Game::updateUpgrade(double now, bool launchPressed, int choice) {
  // Ignore input for a moment, so a click meant for the ball doesn't pick a card.
  if (now - upgradeShownAt < config::relics::pickDelayMs) return;
  if (choice >= 0 && choice < static_cast<int>(offers.size())) {
    pickRelic(choice);
  } else if (launchPressed) {
    pickRelic(hoveredCard());
  }
}

void Game::pickRelic(int index) {
  const Relic& relic = *offers[index];
  relics.add(relic.id);
  if (relic.id == RelicId::SpareHeart) gainLives(static_cast<int>(relic.value));
  if (relic.id == RelicId::GlassCannon) lives = 1;
  startLevel(level + 1);
}

void Game::gainLives(int count) {
  const int max = relics.has(RelicId::GlassCannon) ? 1 : INT_MAX;
  lives = std::max(lives, std::min(max, lives + count));
}

Game::CardLayout Game::cardLayout() const {
  namespace card = config::relics::card;
  namespace view = config::view;
  const float count = static_cast<float>(offers.size());
  const float needed = count * card::width + (count - 1) * card::gap;
  const float scale =
      std::min({1.0f, (view::width - 2 * card::sideMargin) / needed, view::height * 0.6f / card::height});
  const float left = (view::width - needed * scale) / 2;
  const float top = (view::height - card::height * scale) / 2 + 30 * scale;

  CardLayout layout{scale, {}};
  for (size_t i = 0; i < offers.size(); ++i) {
    const float x = left + static_cast<float>(i) * (card::width + card::gap) * scale;
    layout.cards.push_back({offers[i], {x, top, card::width * scale, card::height * scale}});
  }
  return layout;
}

int Game::hoveredCard() const {
  int best = 0;
  float bestDistance = INFINITY;
  const CardLayout layout = cardLayout();
  for (size_t i = 0; i < layout.cards.size(); ++i) {
    const Rectangle& box = layout.cards[i].box;
    const float distance = std::abs(box.x + box.width / 2 - pointerX);
    if (distance < bestDistance) {
      best = static_cast<int>(i);
      bestDistance = distance;
    }
  }
  return best;
}

// --- the ball ------------------------------------------------------------------

// The ball moves in small steps, no longer than its radius, so a fast ball
// can't pass through a brick or the paddle between two ticks.
void Game::moveBall(size_t index) {
  // Splitter can add a ball (and move the vector) while this one moves, so
  // always reach it through its index.
  auto ball = [&]() -> Ball& { return balls[index]; };
  ball().startTick();
  ball().recordTrail();
  const int steps = std::max(1, static_cast<int>(std::ceil(ball().distancePerTick() / ball().radius)));
  for (int i = 0; i < steps; ++i) {
    ball().update(1.0f / steps);
    if (collision::ballPaddle(ball(), paddle)) {  // also sets the spin
      breakCombo();
      spinHit = SpinHit{ball().spinStrength(), std::abs(paddle.velocity), ball().x, tick};
    }
    if (barrierRemaining > 0 && collision::ballBarrier(ball(), barrierY())) {
      particles.burst(ball().x - 6, barrierY() - 2, 12, 2, config::barrier::color, 0.4f);
    }
    const float strength = ball().spinStrength();  // before the bounce weakens it
    std::vector<BrickHit> hits = collision::ballBricks(ball(), bricks);
    const std::vector<BrickHit> blasted = spinBlast(ball(), hits, strength);
    hits.insert(hits.end(), blasted.begin(), blasted.end());
    const Ball hitter = ball();
    handleBrickHits(hits, &hitter);
    if (ball().isBelowScreen()) return;
  }
}

std::vector<BrickHit> Game::spinBlast(const Ball& ball, const std::vector<BrickHit>& hits, float strength) {
  using namespace config::spin::blast;
  std::vector<BrickHit> caught;
  if (hits.empty() || strength < minStrength) return caught;

  const float radius = maxRadius * strength;
  blasts.push_back({ball.x, ball.y, radius, strength, tick});
  addShake(config::juice::shake::blastMin + (config::juice::shake::blastMax - config::juice::shake::blastMin) * strength);
  particles.burst(ball.x - radius, ball.y - radius, radius * 2, radius * 2, color, 1 + strength);
  for (auto& row : bricks.grid) {
    for (auto& cell : row) {
      if (!cell || !cell->alive) continue;
      Brick& brick = *cell;
      const bool struck = std::any_of(hits.begin(), hits.end(), [&](const BrickHit& h) { return h.brick == &brick; });
      if (struck) continue;
      if (!collision::circleRect(ball.x, ball.y, radius, {brick.x, brick.y, brick.width, brick.height}).hit) continue;
      const int dealt = brick.hit(damage);
      caught.push_back({&brick, dealt, !brick.alive});
    }
  }
  return caught;
}

float Game::comboMultiplier(int hits) {
  using namespace config::combo;
  return std::min(maxMultiplier, 1 + static_cast<float>(hits / hitsPerStep) * stepBonus);
}

void Game::addCombo() {
  const float before = comboMultiplier();
  ++combo;
  bestCombo = std::max(bestCombo, combo);
  if (comboMultiplier() > before) comboPopAt = nowMs();
}

// Splitter: every `splitEvery / stacks` broken bricks, the ball splits.
void Game::splitBall(const Ball* ball) {
  const int stacks = relics.stacks(RelicId::Splitter);
  if (stacks == 0 || !ball) return;
  using namespace config::relics;
  if (++splitProgress < (splitEvery + stacks - 1) / stacks) return;
  splitProgress = 0;
  if (static_cast<int>(balls.size()) < maxBalls) balls.push_back(ball->split(splitAngle));
}

// Volatile: a broken brick blasts every brick around it for 1 damage. The
// hits are returned so they can explode in turn.
std::vector<BrickHit> Game::explode(Brick& brick) {
  addShake(config::juice::shake::explosion);
  particles.burst(brick.x - brick.width / 2, brick.y - brick.height, brick.width * 2, brick.height * 3,
                  config::relics::explosionColor, 1.5f);
  std::vector<BrickHit> hits;
  for (Brick* other : bricks.neighbors(brick)) {
    const int dealt = other->hit(1);
    hits.push_back({other, dealt, !other->alive});
  }
  return hits;
}

void Game::handleBrickHits(const std::vector<BrickHit>& hits, const Ball* ball) {
  if (hits.empty()) return;
  if (!ball && !balls.empty()) ball = &balls.front();
  // Splitter may grow `balls`, so work from a copy of the hitting ball.
  const std::optional<Ball> hitter = ball ? std::optional<Ball>(*ball) : std::nullopt;

  const float glass = relics.has(RelicId::GlassCannon) ? 2.0f : 1.0f;
  const float pointsPerHit = config::bricks::points * (1 + relics.bonus(RelicId::Greed)) * glass;
  const float echo = relics.has(RelicId::Echo) ? 0.5f : 1.0f;
  const float chance = (dropChance + relics.bonus(RelicId::Lucky)) * echo;
  const float explodeChance = relics.bonus(RelicId::Volatile);

  std::deque<BrickHit> queue(hits.begin(), hits.end());
  while (!queue.empty()) {
    const BrickHit hit = queue.front();
    queue.pop_front();
    Brick& brick = *hit.brick;
    addCombo();
    score += static_cast<int>(std::lround(pointsPerHit * static_cast<float>(hit.damage) * comboMultiplier()));
    if (!hit.destroyed) {
      particles.burst(brick.x, brick.y, brick.width, brick.height, brick.color, 0.35f);
      continue;
    }
    particles.burst(brick.x, brick.y, brick.width, brick.height, brick.color);
    broken.push_back({{brick.x, brick.y, brick.width, brick.height}, brick.color});
    if (random01() < chance) {
      PowerUp p;
      p.x = brick.x + brick.width / 2;
      p.y = brick.y + brick.height / 2;
      p.kind = PowerUp::pickType(random01());
      powerUps.push_back(p);
    }
    splitBall(hitter ? &*hitter : nullptr);
    if (explodeChance > 0 && random01() < explodeChance) {
      const std::vector<BrickHit> blasted = explode(brick);
      queue.insert(queue.end(), blasted.begin(), blasted.end());
    }
  }
}

float Game::random01() {
  if (fixedRandom) return fixedRandom();
  return std::uniform_real_distribution<float>(0.0f, 1.0f)(rng);
}

// --- power-ups -----------------------------------------------------------------

void Game::updatePowerUps(double now) {
  const float paddleCenter = paddle.x + paddle.width / 2;
  for (PowerUp& p : powerUps) {
    p.update();
    if (magnetActive) {
      const float pull = (paddleCenter - p.x) * config::effects::magnetPull;
      p.x += std::clamp(pull, -config::effects::magnetMaxSpeed, config::effects::magnetMaxSpeed);
    }
    if (collision::paddlePowerUp(p, paddle)) {
      p.alive = false;
      collectPowerUp(p.kind, now);
    }
  }
  powerUps.erase(std::remove_if(powerUps.begin(), powerUps.end(),
                                [](const PowerUp& p) { return !p.alive || p.isBelowScreen(); }),
                 powerUps.end());
}

// Picking up a timed power-up (again) runs it from now; they never stack.
// Echo makes every power-up count twice.
void Game::collectPowerUp(PowerUpKind kind, double now) {
  const int echo = relics.has(RelicId::Echo) ? 2 : 1;
  if (kind == PowerUpKind::ExtraLife) {
    gainLives(echo);
    return;
  }
  effectsUntil[static_cast<int>(kind)] =
      now + config::powerUps::typeOf(kind).durationMs * (1 + relics.bonus(RelicId::LongFuse)) * echo;
}

bool Game::isActive(PowerUpKind kind, double now) const { return now < effectsUntil[static_cast<int>(kind)]; }

void Game::applyEffects(double now) {
  using namespace config::effects;
  using K = PowerUpKind;
  const float wide = 1 + relics.bonus(RelicId::Wide);
  paddle.setScale(wide * (isActive(K::Expand, now) ? expandScale : 1) * (isActive(K::Shrink, now) ? shrinkScale : 1));
  const float speedScale = (isActive(K::Fast, now) ? fastScale : 1) * (isActive(K::Slow, now) ? slowScale : 1);
  const int damage = (1 + static_cast<int>(relics.bonus(RelicId::Heavy))) * (relics.has(RelicId::GlassCannon) ? 2 : 1);
  const int maxCharges = static_cast<int>(relics.bonus(RelicId::Ricochet));
  for (Ball& ball : balls) {
    ball.speedScale = speedScale;
    ball.fireball = isActive(K::Fireball, now);
    ball.damage = damage;
    ball.maxCharges = maxCharges;
  }
  paddle.reversed = isActive(K::Reverse, now);
  magnetActive = isActive(K::Magnet, now);
  barrierRemaining = std::max(0.0, effectsUntil[static_cast<int>(K::Barrier)] - now);
}

void Game::loseLife() {
  --lives;
  balls.assign(1, newBall());
  breakCombo();
  addShake(config::juice::shake::lifeLost);
  powerUps.clear();
  effectsUntil.fill(0);
  state = lives > 0 ? GameState::Ready : GameState::Lost;
  if (state == GameState::Lost) collapseBricks();
}

// --- effects (config::juice) ---------------------------------------------------

// Every brick starts above the field and waits its turn: bottom rows first,
// and from the middle out within a row.
void Game::startIntro() {
  using namespace config::juice::intro;
  const float middle = static_cast<float>(bricks.cols - 1) / 2;
  for (auto& row : bricks.grid) {
    for (auto& cell : row) {
      if (!cell) continue;
      Brick& b = *cell;
      b.dropDelay = (bricks.rows - 1 - b.row) * rowDelay +
                    static_cast<int>(std::abs(static_cast<float>(b.col) - middle) * colDelay);
      b.dropY = -(b.y + b.height + startGap);
      b.dropSpeed = 0;
      b.landed = false;
    }
  }
  introRunning = true;
}

// Each brick falls under gravity and bounces when it reaches its spot,
// losing most of its speed, until it's too slow to bounce again.
void Game::updateIntro() {
  using namespace config::juice::intro;
  bool anyFalling = false;
  for (auto& row : bricks.grid) {
    for (auto& cell : row) {
      if (!cell || cell->landed) continue;
      Brick& b = *cell;
      anyFalling = true;
      if (b.dropDelay > 0) {
        --b.dropDelay;
        continue;
      }
      b.dropSpeed += gravity;
      b.dropY += b.dropSpeed;
      if (b.dropY < 0) continue;
      // It hit its spot: a few sparks where it lands.
      particles.burst(b.x, b.y + b.height - 2, b.width, 2, b.color, std::min(0.25f, b.dropSpeed / 60));
      b.dropY = 0;
      if (b.dropSpeed < settleSpeed) {
        b.dropSpeed = 0;
        b.landed = true;
      } else {
        b.dropSpeed = -b.dropSpeed * bounce;
      }
    }
  }
  introRunning = anyFalling;
}

void Game::finishIntro() {
  for (auto& row : bricks.grid) {
    for (auto& cell : row) {
      if (!cell) continue;
      cell->dropY = cell->dropSpeed = 0;
      cell->dropDelay = 0;
      cell->landed = true;
    }
  }
  introRunning = false;
}

void Game::breakCombo() {
  const float multiplier = comboMultiplier();
  combo = 0;
  if (multiplier <= 1) return;

  using namespace config::juice::comboBreak;
  char label[16];
  std::snprintf(label, sizeof label, "×%g", multiplier);
  ComboBreak shatter{label, tick, {}};
  // The pieces fly apart from the middle, a little upwards, spinning.
  for (int r = 0; r < rows; ++r) {
    for (int c = 0; c < cols; ++c) {
      const float outward = static_cast<float>(c) - static_cast<float>(cols - 1) / 2;
      ComboBreak::Piece p{c, r, 0, 0, 0, 0, 0, 0};
      p.dx = outward * 1.4f + (random01() - 0.5f);
      p.dy = -1.5f - random01() * 2 + static_cast<float>(r) * 0.8f;
      p.spin = (random01() - 0.5f) * 0.3f;
      shatter.pieces.push_back(p);
    }
  }
  comboBreak = shatter;
}

void Game::updateComboBreak() {
  if (!comboBreak) return;
  if (tick - comboBreak->at > config::juice::comboBreak::ticks) {
    comboBreak.reset();
    return;
  }
  for (ComboBreak::Piece& p : comboBreak->pieces) {
    p.dy += config::juice::comboBreak::gravity;
    p.x += p.dx;
    p.y += p.dy;
    p.angle += p.spin;
  }
}

// Every brick left is handed to the debris to come crashing down.
void Game::collapseBricks() {
  for (auto& row : bricks.grid) {
    for (auto& cell : row) {
      if (!cell || !cell->alive) continue;
      collapsed.push_back({{cell->x, cell->y, cell->width, cell->height}, cell->color, cell->isArmored()});
      cell->alive = false;
    }
  }
  addShake(config::juice::shake::collapse);
}

// A smooth wobble that's strongest right after a big event: trauma squared,
// so small knocks barely move the field and big ones really shake it.
Vector2 Game::shakeOffset() const {
  if (shake <= 0) return {0, 0};
  const float amount = config::juice::shake::maxOffset * shake * shake;
  const float t = static_cast<float>(tick);
  return {amount * std::sin(t * 1.9f) * std::cos(t * 0.7f), amount * std::sin(t * 2.3f + 1.0f) * std::cos(t * 1.1f)};
}

// --- drawing -------------------------------------------------------------------

void Game::drawField(float blend, float unitsPerPixel, const Debris* debris) const {
  starfield.draw(unitsPerPixel);
  bricks.draw();
  if (debris) debris->draw(blend);  // it keeps falling whatever the state
  particles.draw();
  drawBlasts();
  for (const PowerUp& p : powerUps) p.draw();
  drawBarrier();
  paddle.draw();
  if (state != GameState::Lost && state != GameState::Won) {
    for (const Ball& ball : balls) ball.draw(state == GameState::Playing ? blend : 1);
  }

  const std::string subtitle = "Best combo " + std::to_string(bestCombo) + " · Click to play again";
  switch (state) {
    case GameState::Upgrade:
      drawUpgrades();
      break;
    case GameState::Playing:
      drawCombo();
      drawComboBreak();
      drawSpinReadout();
      break;
    case GameState::Won:
      drawMessage("MISSION COMPLETE", subtitle.c_str(), config::layout::accent);
      break;
    case GameState::Lost:
      drawMessage("GAME OVER", subtitle.c_str(), config::bricks::colors[0]);
      break;
    case GameState::Ready:
      drawComboBreak();
      draw::textCentered("Click to launch", config::view::width / 2, config::view::height * 0.62f, 20,
                         config::layout::subtle);
      break;
  }
}

void Game::prepareDraw() const {
  if (!comboBreak || comboBreak->label == labelText) return;
  if (labelTexture.id != 0) UnloadRenderTexture(labelTexture);
  labelText = comboBreak->label;
  const Vector2 m = draw::measure(labelText.c_str(), labelRenderSize, true);
  labelTexture = LoadRenderTexture(static_cast<int>(m.x + 2 * labelPad), static_cast<int>(m.y + 2 * labelPad));
  SetTextureFilter(labelTexture.texture, TEXTURE_FILTER_BILINEAR);
  BeginTextureMode(labelTexture);
  ClearBackground(BLANK);
  // Fully opaque: drawing see-through text into an empty texture would
  // square its alpha and leave it faint. The glow is added when it's drawn.
  draw::textCentered(labelText.c_str(), static_cast<float>(labelTexture.texture.width) / 2, labelPad, labelRenderSize,
                     config::combo::color, true);
  EndTextureMode();
}

// The label in a grid of pieces, each flying and turning on its own, fading out.
void Game::drawComboBreak() const {
  if (!comboBreak || comboBreak->label != labelText || labelTexture.id == 0) return;
  using namespace config::juice::comboBreak;
  const Texture2D& tex = labelTexture.texture;
  const float scale = labelSize / labelRenderSize;
  const float w = static_cast<float>(tex.width) * scale;
  const float h = static_cast<float>(tex.height) * scale;
  // Where drawCombo drew the label: centred, with its top at this y.
  const float textTop = topFromBaseline(config::view::height * 0.68f, labelSize);
  const float left = config::view::width / 2 - w / 2;
  const float top = textTop - labelPad * scale;

  const float fade = 1 - static_cast<float>(tick - comboBreak->at) / ticks;
  const float pieceW = w / cols, pieceH = h / rows;
  const float srcW = static_cast<float>(tex.width) / cols, srcH = static_cast<float>(tex.height) / rows;
  for (const ComboBreak::Piece& p : comboBreak->pieces) {
    // A render texture is stored upside down, hence the flipped source rows.
    const Rectangle source = {p.col * srcW, static_cast<float>(tex.height) - (p.row + 1) * srcH, srcW, -srcH};
    const Vector2 center = {left + (p.col + 0.5f) * pieceW + p.x, top + (p.row + 0.5f) * pieceH + p.y};
    const float degrees = p.angle * 180 / config::pi;
    const float alpha = std::max(0.0f, fade);
    // a soft glow: the same piece a little bigger, added on top of the background
    BeginBlendMode(BLEND_ADDITIVE);
    DrawTexturePro(tex, source, {center.x, center.y, pieceW * 1.25f, pieceH * 1.25f},
                   {pieceW * 0.625f, pieceH * 0.625f}, degrees, Fade(WHITE, 0.3f * alpha));
    EndBlendMode();
    DrawTexturePro(tex, source, {center.x, center.y, pieceW, pieceH}, {pieceW / 2, pieceH / 2}, degrees,
                   Fade(WHITE, 0.85f * alpha));
  }
}

// The multiplier sits under the bricks and pops when it goes up.
void Game::drawCombo() const {
  const float multiplier = comboMultiplier();
  if (multiplier <= 1) return;
  using namespace config::combo;
  const float pop = comboPopAt ? std::max(0.0f, 1 - static_cast<float>((nowMs() - *comboPopAt) / popMs)) : 0;
  const float cx = config::view::width / 2;
  const float y = config::view::height * 0.68f;
  const float size = std::round(34 * (1 + 0.4f * pop));
  const std::string label = std::string("×") + TextFormat("%g", multiplier);
  draw::glowText(label.c_str(), cx, topFromBaseline(y, size), size, Fade(color, 0.8f), color, 16 + 20 * pop);
  draw::textCentered(TextFormat("%d HIT COMBO", combo), cx, topFromBaseline(y + 22, 13), 13,
                     Fade(config::layout::subtle, 0.8f), true);
}

// Shows the spin and paddle speed of the last hit for a moment, fading out.
void Game::drawSpinReadout() const {
  if (!spinHit) return;
  const float fade = 1 - static_cast<float>(tick - spinHit->at) / config::spin::readoutTicks;
  if (fade <= 0) return;

  const float x = std::clamp(spinHit->x, 60.0f, config::view::width - 60);
  const float y = paddle.y() - 58;
  draw::textCentered(TextFormat("SPIN %d%%", static_cast<int>(std::lround(spinHit->strength * 100))), x, y, 20,
                     Fade(config::spin::auraColor, fade), true);
  draw::textCentered(TextFormat("paddle speed %.1f", spinHit->paddleSpeed), x, y + 22, 12,
                     Fade(config::layout::subtle, fade), true);
}

void Game::drawUpgrades() const {
  const CardLayout layout = cardLayout();
  if (layout.cards.empty()) return;
  const float scale = layout.scale;
  const float cx = config::view::width / 2;
  const float titleY = layout.cards[0].box.y - 62 * scale;

  DrawRectangle(0, 0, static_cast<int>(config::view::width), static_cast<int>(config::view::height), {2, 3, 10, 178});
  const float titleSize = std::round(40 * scale);
  draw::glowText(TextFormat("LEVEL %d CLEAR", level + 1), cx, topFromBaseline(titleY, titleSize), titleSize,
                 config::layout::title, config::bricks::colors[4], 20);
  const float hintSize = std::round(16 * scale);
  draw::textCentered(TextFormat("Choose an upgrade for this run · click or press 1–%d",
                                static_cast<int>(layout.cards.size())),
                     cx, topFromBaseline(titleY + 30 * scale, hintSize), hintSize, config::layout::subtle);

  const int hovered = hoveredCard();
  for (size_t i = 0; i < layout.cards.size(); ++i) {
    drawCard(layout.cards[i], static_cast<int>(i), static_cast<int>(i) == hovered, scale);
  }
}

void Game::drawCard(const Card& card, int index, bool hovered, float scale) const {
  const Relic& relic = *card.relic;
  Rectangle box = card.box;
  if (hovered) box.y -= 10 * scale;
  const float cx = box.x + box.width / 2;
  const float radius = 16 * scale;
  auto px = [&](float size) { return std::round(size * scale); };
  auto at = [&](float baseline, float size) { return topFromBaseline(box.y + baseline * scale, px(size)); };

  if (hovered) {
    draw::glowRect(box, radius, {30, 41, 59, 247}, relic.color, 24);
  } else {
    draw::roundedRect(box, radius, {15, 23, 42, 235});
  }
  draw::roundedRectLines(box, radius, hovered ? 2.5f : 1.5f, Fade(relic.color, hovered ? 1.0f : 0.45f));

  draw::text(TextFormat("%d", index + 1), box.x + 14 * scale, at(24, 14), px(14), config::layout::muted, true);
  const auto& rarity = config::relics::rarity[static_cast<int>(relic.rarity)];
  draw::textRight(rarity.name, box.x + box.width - 14 * scale, at(24, 11), px(11), rarity.color, true);

  // the gem: a glowing diamond in the relic's color
  const Vector2 gem = {cx, box.y + 62 * scale};
  const float gemSize = 22 * scale;
  for (int i = 4; i >= 1; --i) DrawPoly(gem, 4, gemSize + i * 4 * scale, 0, Fade(relic.color, 0.08f));
  DrawPoly(gem, 4, gemSize, 0, relic.color);

  draw::textCentered(relic.name, cx, at(124, 21), px(21), config::layout::title, true);
  const std::vector<std::string> lines = draw::wrap(relic.description, box.width - 36 * scale, px(15));
  for (size_t i = 0; i < lines.size(); ++i) {
    draw::textCentered(lines[i].c_str(), cx, at(156 + static_cast<float>(i) * 21, 15), px(15),
                       config::layout::subtle);
  }

  const int owned = relics.stacks(relic.id);
  std::string footer = owned > 0 ? TextFormat("OWNED %d / %d", owned, relic.maxStacks) : "NEW";
  if (relic.maxStacks == config::relics::unlimited) footer = "INSTANT";
  draw::textCentered(footer.c_str(), cx, topFromBaseline(box.y + box.height - 22 * scale, px(13)), px(13), relic.color,
                     true);
}

// A glowing line just above the bottom edge. It blinks in its last two
// seconds so you can see it's about to go.
void Game::drawBarrier() const {
  if (!(barrierRemaining > 0) || (state != GameState::Playing && state != GameState::Ready)) return;
  if (barrierRemaining < config::barrier::blinkMs && static_cast<int>(barrierRemaining / 150) % 2 == 0) return;
  const float y = barrierY();
  BeginBlendMode(BLEND_ADDITIVE);
  const std::pair<float, float> layers[] = {{10.0f, 0.12f}, {5.0f, 0.25f}, {1.5f, 1.0f}};
  for (const auto& [width, alpha] : layers) {
    DrawLineEx({0, y}, {config::view::width, y}, width, Fade(config::barrier::color, alpha));
  }
  EndBlendMode();
}

// A ring that grows to the blast radius and fades, with a flash inside it.
void Game::drawBlasts() const {
  BeginBlendMode(BLEND_ADDITIVE);
  for (const Blast& b : blasts) {
    const float t = static_cast<float>(tick - b.at) / config::spin::blast::ringTicks;
    const float r = b.radius * (0.4f + 0.6f * std::sqrt(t));
    const float fade = 1 - t;
    DrawCircleV({b.x, b.y}, r, Fade(config::spin::blast::color, 0.18f * fade));
    DrawRing({b.x, b.y}, r - 2 - 3 * b.strength, r, 0, 360, 48, Fade(config::spin::blast::color, 0.9f * fade));
  }
  EndBlendMode();
}

void Game::drawMessage(const char* title, const char* subtitle, Color glow) const {
  const float cx = config::view::width / 2;
  const float cy = config::view::height / 2;
  DrawRectangle(0, 0, static_cast<int>(config::view::width), static_cast<int>(config::view::height),
                {2, 3, 10, 150});
  draw::glowText(title, cx, topFromBaseline(cy, 44), 44, config::layout::title, glow, 20);
  draw::textCentered(subtitle, cx, topFromBaseline(cy + 38, 16), 16, config::layout::subtle);
}

// Score, best and level on the left of the field; lives and relics on the
// right, like the HTML panels.
void Game::drawPanels(Rectangle field, float uiScale, int bestScore, bool shakeOn) const {
  using namespace config::layout;
  const float size = std::max(13.0f, 22 * uiScale);
  const float label = size * 0.75f;
  const float leftEdge = field.x - gutter;
  const float rightEdge = field.x + field.width + gutter;
  float y = field.y + gutter;

  const auto& map = config::levels::maps[level];
  draw::textRight("SCORE", leftEdge, y, label, muted, true);
  draw::textRight(TextFormat("%d", score), leftEdge, y + label * 1.3f, size * 2, text, true);
  y += size * 4.5f;
  draw::textRight("BEST", leftEdge, y, label, muted, true);
  draw::textRight(TextFormat("%d", std::max(bestScore, score)), leftEdge, y + label * 1.3f, size * 1.2f, subtle, true);
  y += size * 3.5f;
  draw::textRight("LEVEL", leftEdge, y, label, muted, true);
  draw::textRight(TextFormat("%d / %d", level + 1, static_cast<int>(config::levels::maps.size())), leftEdge,
                  y + label * 1.3f, size * 1.4f, text, true);
  draw::textRight(TextFormat("%.*s", static_cast<int>(map.name.size()), map.name.data()), leftEdge,
                  y + label * 1.3f + size * 1.6f, size, accent);

  y = field.y + gutter;
  draw::text("LIVES", rightEdge, y, label, muted, true);
  const float r = size * 0.4f;
  const int icons = std::min(lives, maxLifeIcons);
  for (int i = 0; i < icons; ++i) {
    DrawCircleV({rightEdge + r + i * r * 2.8f, y + label * 1.3f + r + 4}, r, config::bricks::colors[0]);
  }
  if (lives > maxLifeIcons) {
    draw::text(TextFormat("+%d", lives - maxLifeIcons), rightEdge + icons * r * 2.8f, y + label * 1.3f, size,
               config::bricks::colors[0], true);
  }

  // Owned relics as coloured chips, with a count once stacked.
  const std::vector<const Relic*> owned = relics.list();
  if (!owned.empty()) {
    y += size * 3.5f;
    draw::text("RELICS", rightEdge, y, label, muted, true);
    y += label * 1.6f;
    const float chipSize = label;
    for (const Relic* relic : owned) {
      const int stacks = relics.stacks(relic->id);
      const char* name = stacks > 1 ? TextFormat("%s ×%d", relic->name, stacks) : relic->name;
      const Vector2 m = draw::measure(name, chipSize, true);
      const Rectangle chip = {rightEdge, y, m.x + chipSize * 1.2f, chipSize * 1.7f};
      draw::roundedRect(chip, chip.height / 2, Fade(relic->color, 0.14f));
      draw::roundedRectLines(chip, chip.height / 2, 1, Fade(relic->color, 0.6f));
      draw::text(name, chip.x + chipSize * 0.6f, chip.y + chipSize * 0.35f, chipSize, relic->color, true);
      y += chip.height + chipSize * 0.5f;
    }
  }

  const float hintY = field.y + field.height - gutter - label;
  draw::text(shakeOn ? "S  shake: on" : "S  shake: off", rightEdge, hintY - label * 3.2f, label, muted);
  draw::text("P  pause", rightEdge, hintY - label * 1.6f, label, muted);
  draw::text("F  fullscreen", rightEdge, hintY, label, muted);
}
