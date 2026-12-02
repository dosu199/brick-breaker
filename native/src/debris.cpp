#include "debris.h"

#include <algorithm>
#include <cmath>

#include "sprites.h"

namespace {

using namespace config::debris;

// Box2D works in metres and likes objects around 0.1 to 10 m, so the field
// (800x960 units) is 20x24 m in the physics world.
constexpr float unitsPerMetre = 40;
b2Vec2 toWorld(float x, float y) { return {x / unitsPerMetre, y / unitsPerMetre}; }

}  // namespace

Debris::Debris() {
  b2WorldDef def = b2DefaultWorldDef();
  def.gravity = {0, gravity};  // y points down, as on screen
  world = b2CreateWorld(&def);

  // Walls and ceiling. No floor, so shards fall out of the field (except
  // while a collapsing wall piles up: see collapse()).
  b2BodyDef wallsDef = b2DefaultBodyDef();
  const b2BodyId walls = b2CreateBody(world, &wallsDef);
  const b2ShapeDef wallShape = b2DefaultShapeDef();
  const float w = config::view::width / unitsPerMetre;
  const float h = config::view::height / unitsPerMetre;
  const b2Polygon left = b2MakeOffsetBox(1, h, {-1, h / 2}, 0);
  const b2Polygon right = b2MakeOffsetBox(1, h, {w + 1, h / 2}, 0);
  const b2Polygon top = b2MakeOffsetBox(w, 1, {w / 2, -1}, 0);
  for (const b2Polygon* box : {&left, &right, &top}) b2CreatePolygonShape(walls, &wallShape, box);

  // The paddle is kinematic: it moves where the game says and shoves shards
  // aside, but they can't push it.
  b2BodyDef paddleDef = b2DefaultBodyDef();
  paddleDef.type = b2_kinematicBody;
  paddleDef.position = toWorld(config::view::width / 2, config::view::height);
  paddle = b2CreateBody(world, &paddleDef);
}

Debris::~Debris() { b2DestroyWorld(world); }

b2BodyId Debris::addBody(Rectangle box, float angle, b2Vec2 velocity, float spin, float gravityScale) {
  b2BodyDef def = b2DefaultBodyDef();
  def.type = b2_dynamicBody;
  def.position = toWorld(box.x + box.width / 2, box.y + box.height / 2);
  def.rotation = b2MakeRot(angle);
  def.linearVelocity = velocity;
  def.angularVelocity = spin;
  def.gravityScale = gravityScale;
  const b2BodyId body = b2CreateBody(world, &def);

  b2ShapeDef shapeDef = b2DefaultShapeDef();
  shapeDef.density = 1;
  shapeDef.friction = 0.4f;
  shapeDef.restitution = 0.35f;
  const b2Polygon shape = b2MakeBox(box.width / 2 / unitsPerMetre, box.height / 2 / unitsPerMetre);
  b2CreatePolygonShape(body, &shapeDef, &shape);
  return body;
}

void Debris::shatter(Rectangle brick, Color color) {
  // Cut the brick into strips of random width.
  float cuts[shardsPerBrick + 1];
  cuts[0] = 0;
  cuts[shardsPerBrick] = 1;
  for (int i = 1; i < shardsPerBrick; ++i) cuts[i] = (i + random(-0.3f, 0.3f)) / shardsPerBrick;

  for (int i = 0; i < shardsPerBrick; ++i) {
    const float width = std::max(3.0f, (cuts[i + 1] - cuts[i]) * brick.width * 0.9f);
    const float height = std::max(3.0f, brick.height * random(0.45f, 0.8f));
    const float cx = brick.x + (cuts[i] + cuts[i + 1]) / 2 * brick.width;
    const float cy = brick.y + brick.height / 2;
    // Fly apart from the brick's centre, a little upwards, spinning.
    const float spread = (cx - (brick.x + brick.width / 2)) / std::max(1.0f, brick.width / 2);
    const b2Vec2 velocity = {spread * random(1.5f, 3.5f) + random(-1, 1), random(-4, -1)};
    const float angle = random(-0.2f, 0.2f);
    const b2BodyId body = addBody({cx - width / 2, cy - height / 2, width, height}, angle, velocity, random(-8, 8), 1);
    shards.push_back({body, width, height, color, false, false, 0, 0, lifeTicks, fadeTicks, b2Body_GetPosition(body), angle});
  }
  // Too many: the oldest go first.
  while (shards.size() > maxShards) removeAt(0);
}

void Debris::collapse(const std::vector<Piece>& bricks) {
  if (bricks.empty()) return;
  namespace collapse = config::juice::collapse;
  float top = bricks.front().box.y, bottom = top;
  for (const Piece& p : bricks) {
    top = std::min(top, p.box.y);
    bottom = std::max(bottom, p.box.y);
  }
  const float rows = std::max(1.0f, bottom - top);
  // A floor across the bottom for the wall to pile up on, for a while.
  if (!hasFloor()) {
    b2BodyDef floorDef = b2DefaultBodyDef();
    floor = b2CreateBody(world, &floorDef);
    const float w = config::view::width / unitsPerMetre;
    const b2Polygon box = b2MakeOffsetBox(w / 2, 1, {w / 2, config::view::height / unitsPerMetre + 1}, 0);
    const b2ShapeDef floorShape = b2DefaultShapeDef();
    b2CreatePolygonShape(floor, &floorShape, &box);
  }
  floorTicks = collapse::floorTicks;
  for (const Piece& p : bricks) {
    // Bottom rows let go first, so the wall comes down from below.
    const float fromBottom = (bottom - p.box.y) / rows;
    const int releaseAt = 1 + static_cast<int>(fromBottom * collapse::releaseTicks + random(0, 8));
    // Slightly smaller than the brick, so neighbours don't start out touching.
    const Rectangle box = {p.box.x + 1, p.box.y + 1, p.box.width - 2, p.box.height - 2};
    const b2BodyId body = addBody(box, 0, {0, 0}, 0, 0);
    shards.push_back({body, p.box.width, p.box.height, p.color, true, p.armored, 0, releaseAt, collapse::lifeTicks,
                      collapse::fadeTicks,
                      b2Body_GetPosition(body), 0});
  }
  while (shards.size() > maxShards) removeAt(0);
}

int Debris::released() const {
  int count = 0;
  for (const Shard& s : shards) {
    if (s.whole && s.age >= s.releaseAt) ++count;
  }
  return count;
}

void Debris::update(Rectangle paddleBox) {
  // Resize the paddle's box when the paddle changes width.
  if (paddleBox.width != paddleWidth) {
    paddleWidth = paddleBox.width;
    std::vector<b2ShapeId> old(static_cast<size_t>(b2Body_GetShapeCount(paddle)));
    b2Body_GetShapes(paddle, old.data(), static_cast<int>(old.size()));
    for (b2ShapeId s : old) b2DestroyShape(s);
    const b2ShapeDef def = b2DefaultShapeDef();
    const b2Polygon box = b2MakeBox(paddleBox.width / 2 / unitsPerMetre, paddleBox.height / 2 / unitsPerMetre);
    b2CreatePolygonShape(paddle, &def, &box);
  }
  // Steer the paddle so it arrives where the game's paddle is by the end of
  // this step, so shards get a real push instead of a teleport.
  const b2Vec2 target = toWorld(paddleBox.x + paddleBox.width / 2, paddleBox.y + paddleBox.height / 2);
  const b2Vec2 now = b2Body_GetPosition(paddle);
  const float step = static_cast<float>(config::stepSeconds);
  b2Body_SetLinearVelocity(paddle, {(target.x - now.x) / step, (target.y - now.y) / step});

  for (Shard& s : shards) {
    s.prevPosition = b2Body_GetPosition(s.body);
    s.prevAngle = b2Rot_GetAngle(b2Body_GetRotation(s.body));
    ++s.age;
    if (s.whole && s.age == s.releaseAt) {
      // Let go: gravity on, and a little nudge so they don't all fall flat.
      b2Body_SetGravityScale(s.body, 1);
      b2Body_SetAwake(s.body, true);
      b2Body_SetLinearVelocity(s.body, {random(-0.6f, 0.6f), random(0, 0.5f)});
      b2Body_SetAngularVelocity(s.body, random(-1.5f, 1.5f));
    }
  }
  // The floor gives way: wake everything resting on it so the pile spills out.
  if (hasFloor() && --floorTicks <= 0) removeFloor();
  b2World_Step(world, step, 4);

  for (size_t i = shards.size(); i-- > 0;) {
    const b2Vec2 p = b2Body_GetPosition(shards[i].body);
    if (shards[i].age > shards[i].life || p.y * unitsPerMetre > config::view::height + 60) removeAt(i);
  }
}

// Drawn layer by layer (every glow, then every body, then the faces and
// sprites) rather than piece by piece: each switch of blend mode or texture
// makes raylib send a separate draw call to the GPU, and piece by piece a
// full collapse was about a thousand calls a frame.
void Debris::draw(float blend) const {
  if (shards.empty()) return;
  struct Placed {
    const Shard* s;
    float x, y, degrees, fade;
  };
  std::vector<Placed> placed;
  placed.reserve(shards.size());
  for (const Shard& s : shards) {
    const b2Vec2 p = b2Body_GetPosition(s.body);
    const float angle = b2Rot_GetAngle(b2Body_GetRotation(s.body));
    // Blend the angle the short way round.
    const float turn = std::remainder(angle - s.prevAngle, 2 * config::pi);
    // Fade out over the last ticks of its life.
    const float fade = std::clamp(static_cast<float>(s.life - s.age) / s.fadeTicks, 0.0f, 1.0f);
    placed.push_back({&s, (s.prevPosition.x + (p.x - s.prevPosition.x) * blend) * unitsPerMetre,
                      (s.prevPosition.y + (p.y - s.prevPosition.y) * blend) * unitsPerMetre,
                      (s.prevAngle + turn * blend) * 180 / config::pi, fade});
  }
  auto rect = [](const Placed& d, float grow, Color color) {
    const Shard& s = *d.s;
    DrawRectanglePro({d.x, d.y, s.width + grow, s.height + grow}, {(s.width + grow) / 2, (s.height + grow) / 2},
                     d.degrees, color);
  };

  BeginBlendMode(BLEND_ADDITIVE);
  for (const Placed& d : placed) rect(d, d.s->whole ? 6.0f : 4.0f, Fade(d.s->color, (d.s->whole ? 0.25f : 0.18f) * d.fade));
  EndBlendMode();
  for (const Placed& d : placed) rect(d, 0, Fade(d.s->color, (d.s->whole ? 1.0f : 0.85f) * d.fade));

  // A whole brick wears its sprites, turned with it; a shard (or a brick
  // without sprites) gets a plain dark glass face.
  const Texture2D* panel = sprites::get(sprites::Id::Brick);
  for (const Placed& d : placed) {
    if (!d.s->whole || !panel) rect(d, -2, Fade({0x06, 0x0a, 0x1a, 255}, 0.55f * d.fade));
  }
  auto stamp = [](const Texture2D& t, const Placed& d) {
    const Shard& s = *d.s;
    DrawTexturePro(t, {0, 0, static_cast<float>(t.width), static_cast<float>(t.height)}, {d.x, d.y, s.width, s.height},
                   {s.width / 2, s.height / 2}, d.degrees, Fade(WHITE, d.fade));
  };
  if (!panel) return;
  for (const Placed& d : placed) {
    if (d.s->whole) stamp(*panel, d);
  }
  if (const Texture2D* armor = sprites::get(sprites::Id::BrickArmor)) {
    for (const Placed& d : placed) {
      if (d.s->whole && d.s->armored) stamp(*armor, d);
    }
  }
}

void Debris::clear() {
  while (!shards.empty()) removeAt(shards.size() - 1);
  if (hasFloor()) removeFloor();
}

void Debris::removeFloor() {
  b2DestroyBody(floor);
  floor = b2_nullBodyId;
  for (Shard& s : shards) {
    b2Body_SetAwake(s.body, true);
    // a little shove, so a pile that has settled tips over the edge
    const b2Vec2 v = b2Body_GetLinearVelocity(s.body);
    b2Body_SetLinearVelocity(s.body, {v.x + random(-1, 1), v.y + 0.5f});
  }
}

void Debris::removeAt(size_t index) {
  b2DestroyBody(shards[index].body);
  shards.erase(shards.begin() + static_cast<std::ptrdiff_t>(index));
}
