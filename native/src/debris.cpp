#include "debris.h"

#include <algorithm>
#include <cmath>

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

  // Walls and ceiling; no floor, so shards fall out of the field.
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

    b2BodyDef def = b2DefaultBodyDef();
    def.type = b2_dynamicBody;
    def.position = toWorld(cx, cy);
    def.rotation = b2MakeRot(random(-0.2f, 0.2f));
    // Fly apart from the brick's centre, a little upwards, spinning.
    const float spread = (cx - (brick.x + brick.width / 2)) / std::max(1.0f, brick.width / 2);
    def.linearVelocity = {spread * random(1.5f, 3.5f) + random(-1, 1), random(-4, -1)};
    def.angularVelocity = random(-8, 8);
    const b2BodyId body = b2CreateBody(world, &def);

    b2ShapeDef shapeDef = b2DefaultShapeDef();
    shapeDef.density = 1;
    shapeDef.friction = 0.4f;
    shapeDef.restitution = 0.35f;
    const b2Polygon box = b2MakeBox(width / 2 / unitsPerMetre, height / 2 / unitsPerMetre);
    b2CreatePolygonShape(body, &shapeDef, &box);

    shards.push_back({body, width, height, color, 0, def.position, b2Rot_GetAngle(def.rotation)});
  }
  // Too many: the oldest go first.
  while (shards.size() > maxShards) removeAt(0);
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
  }
  b2World_Step(world, step, 4);

  for (size_t i = shards.size(); i-- > 0;) {
    const b2Vec2 p = b2Body_GetPosition(shards[i].body);
    if (shards[i].age > lifeTicks || p.y * unitsPerMetre > config::view::height + 40) removeAt(i);
  }
}

void Debris::draw(float blend) const {
  for (const Shard& s : shards) {
    const b2Vec2 p = b2Body_GetPosition(s.body);
    const float angle = b2Rot_GetAngle(b2Body_GetRotation(s.body));
    // Blend the angle the short way round.
    float turn = angle - s.prevAngle;
    turn = std::remainder(turn, 2 * config::pi);
    const float x = (s.prevPosition.x + (p.x - s.prevPosition.x) * blend) * unitsPerMetre;
    const float y = (s.prevPosition.y + (p.y - s.prevPosition.y) * blend) * unitsPerMetre;
    const float degrees = (s.prevAngle + turn * blend) * 180 / config::pi;

    // Fade out over the last ticks of its life.
    const float fade = std::clamp(static_cast<float>(lifeTicks - s.age) / fadeTicks, 0.0f, 1.0f);
    const Rectangle r = {x, y, s.width, s.height};
    const Vector2 origin = {s.width / 2, s.height / 2};
    BeginBlendMode(BLEND_ADDITIVE);
    DrawRectanglePro({x, y, s.width + 4, s.height + 4}, {origin.x + 2, origin.y + 2}, degrees, Fade(s.color, 0.18f * fade));
    EndBlendMode();
    DrawRectanglePro(r, origin, degrees, Fade(s.color, 0.85f * fade));
    // the dark glass face, like the brick sprite
    DrawRectanglePro({x, y, s.width - 2, s.height - 2}, {origin.x - 1, origin.y - 1}, degrees,
                     Fade({0x06, 0x0a, 0x1a, 255}, 0.55f * fade));
  }
}

void Debris::clear() {
  while (!shards.empty()) removeAt(shards.size() - 1);
}

void Debris::removeAt(size_t index) {
  b2DestroyBody(shards[index].body);
  shards.erase(shards.begin() + static_cast<std::ptrdiff_t>(index));
}
