const assert = require('node:assert/strict');
const test = require('node:test');
const { loadScripts, createDrawingContext } = require('./helpers');

const WORLD = { width: 700, height: 400 };
const FILES = ['config.js', 'assets.js', 'render.js', 'starfield.js', 'input.js', 'paddle.js', 'ball.js', 'bricks.js', 'collision.js', 'powerup.js', 'particles.js', 'relics.js', 'game.js'];

function load() {
  return loadScripts(FILES, ['CONFIG', 'Ball', 'Brick', 'Collision', 'Game', 'Paddle'], { Math, window: { addEventListener() {} } });
}

function createGame(exports) {
  const canvas = {
    getContext: () => createDrawingContext(),
    clientWidth: WORLD.width,
    clientHeight: WORLD.height,
    addEventListener() {},
  };
  return new exports.Game(canvas, { update() {} });
}

const near = (a, b) => Math.abs(a - b) < 1e-9;
test('the paddle tracks how fast it is moving', () => {
  const { Paddle } = load();
  const paddle = new Paddle({ ...WORLD });
  paddle.update({ mouseX: 300 });

  for (let i = 0; i < 20; i++) paddle.update({ mouseX: 310 + i * 10 });
  assert.ok(Math.abs(paddle.velocity - 10) < 1e-3, 'settles on the movement per tick');

  for (let i = 0; i < 40; i++) paddle.update({ mouseX: 500 });
  assert.ok(Math.abs(paddle.velocity) < 1e-6, 'and back to zero when it stops');
});

test('hitting a wall kills the paddle speed, and moving back works at once', () => {
  const { Paddle } = load();
  const paddle = new Paddle({ ...WORLD });
  const input = { mouseX: 300 };
  paddle.update(input);
  for (let i = 0; i < 5; i++) {
    input.mouseX += 30;
    paddle.update(input);
  }
  assert.ok(paddle.velocity > 10, 'moving fast to the right');

  input.mouseX = WORLD.width + 500; // pushed far past the right wall
  paddle.update(input);
  assert.equal(paddle.x, WORLD.width - paddle.width, 'stopped at the wall');
  assert.equal(paddle.velocity, 0, 'all speed is lost');
  assert.equal(input.mouseX, WORLD.width - paddle.width / 2, 'the overshoot is thrown away');

  input.mouseX -= 20;
  paddle.update(input);
  assert.equal(paddle.x, WORLD.width - paddle.width - 20, 'moving back moves the paddle straight away');
  assert.ok(paddle.velocity < 0);
});

test('a paddle hit spins the ball and sends it the way the setting says, smoothly capped, replacing old spin', () => {
  const exports = load();
  const { CONFIG, Collision } = exports;
  const game = createGame(exports);
  game.input.launchRequested = true;
  game.update(0);
  const { paddle, ball } = game;
  const { fullSpeed, max } = CONFIG.spin;
  const hitWith = (velocity, spin = 0) => {
    paddle.velocity = velocity;
    Object.assign(ball, { x: paddle.x + paddle.width / 2, y: paddle.y - ball.radius + 1, dx: 0, dy: 3, spin });
    Collision.ballPaddle(ball, paddle);
    return ball.spin;
  };

  assert.ok(near(hitWith(10), max * Math.tanh(10 / fullSpeed)), 'rises smoothly with the paddle speed');
  assert.ok(hitWith(20) > hitWith(10) && hitWith(10) > hitWith(5), 'faster swipes spin more');
  assert.ok(hitWith(10) > 0, 'moving right spins it clockwise');
  assert.ok(hitWith(-10) < 0, 'moving left gives negative spin');
  assert.ok(near(hitWith(1000), max), 'levels off at the maximum');
  assert.ok(near(hitWith(-1000), -max));
  assert.equal(hitWith(0, max), 0, 'a still paddle resets old spin');
  assert.ok(near(hitWith(-10, max), -max * Math.tanh(10 / fullSpeed)), 'a swipe the other way overrides it');

  // the swipe adds curve only: the launch angle still comes from where the ball lands
  const launch = velocity => {
    paddle.velocity = velocity;
    Object.assign(ball, { x: paddle.x + paddle.width / 2, y: paddle.y - ball.radius + 1, dx: 0, dy: 3 });
    Collision.ballPaddle(ball, paddle);
    return Math.atan2(ball.dx, -ball.dy);
  };
  const { launchKick, direction } = CONFIG.spin;
  assert.equal(direction, -1, 'the ball goes against the swipe');
  assert.ok(near(launch(0), 0), 'a still paddle sends a center hit straight up');
  assert.ok(launch(10) < 0, 'swiping right sends it off to the left');
  assert.ok(launch(-10) > 0, 'swiping left sends it off to the right');
  assert.ok(near(launch(10), direction * launchKick * Math.tanh(10 / fullSpeed)), 'tilted by the kick');
  assert.ok(Math.abs(launch(20)) > Math.abs(launch(10)), 'a faster swipe sends it further');
  paddle.velocity = 1000 * direction;
  Object.assign(ball, { x: paddle.x + paddle.width, y: paddle.y - ball.radius + 1, dx: 0, dy: 3 });
  Collision.ballPaddle(ball, paddle);
  assert.ok(near(Math.atan2(ball.dx, -ball.dy), CONFIG.ball.maxBounceAngle), 'never past the steepest launch angle');

  // through the real game loop: a right swipe sends it left and curves it left
  paddle.velocity = 20;
  Object.assign(ball, { x: paddle.x + paddle.width / 2, y: paddle.y - ball.radius - 1, dx: 0, dy: 3, spin: 0 });
  game.moveBall(ball);
  assert.ok(ball.spin > 0);
  const leaving = ball.dx;
  assert.ok(leaving < 0, 'leaves to the left');
  for (let i = 0; i < 5; i++) ball.update();
  assert.ok(ball.dx < leaving, 'and curves further left');
});

test('spin turns the direction by the spin each tick at constant speed, and fades', () => {
  const { CONFIG, Ball } = load();
  const ball = new Ball({ width: 100000, height: 100000 });
  const spin = CONFIG.spin.max;
  Object.assign(ball, { x: 50000, y: 50000, dx: 0, dy: -10, spin });
  const heading = () => Math.atan2(ball.dx, -ball.dy);

  ball.update();
  assert.ok(near(heading(), spin * CONFIG.spin.direction), 'turned by exactly the spin, the set way');
  assert.ok(near(Math.hypot(ball.dx, ball.dy), 10), 'speed is unchanged');
  assert.ok(near(ball.spin, spin * CONFIG.spin.decay), 'spin fades');

  for (let i = 0; i < 1000; i++) ball.update();
  assert.equal(ball.spin, 0, 'and eventually stops');
});

test('the paddle speed is averaged, so uneven mouse updates give a steady value', () => {
  const { Paddle } = load();
  const paddle = new Paddle({ ...WORLD });
  const input = { mouseX: 100 };
  paddle.update(input);
  // 10 units per tick on average, but arriving as 20, 0, 20, 0 ...
  const seen = [];
  for (let i = 0; i < 24; i++) {
    if (i % 2 === 0) input.mouseX += 20;
    paddle.update(input);
    if (i >= 12) seen.push(paddle.velocity);
  }
  for (const v of seen) assert.ok(Math.abs(v - 10) <= 20 / 6 + 1e-9, `steady near 10, got ${v}`);
});

test('a curving ball flies a smooth arc that bends a bounded amount', () => {
  const { CONFIG, Ball } = load();
  const ball = new Ball({ width: 100000, height: 100000 });
  Object.assign(ball, { x: 50000, y: 50000, dx: 0, dy: -7.5, spin: CONFIG.spin.max * CONFIG.spin.direction });
  const heading = () => Math.atan2(ball.dx, -ball.dy) * 180 / Math.PI;
  const turns = [];
  let last = heading();
  for (let i = 0; i < 400; i++) {
    ball.update();
    turns.push(heading() - last);
    last = heading();
  }
  for (let i = 1; i < turns.length; i++) assert.ok(turns[i] <= turns[i - 1] + 1e-9, 'the turn only ever eases off');
  assert.ok(last > 30 && last < 55, `bends a clear but bounded amount, got ${last}`);
});

test('a curve rounds off before the steepest angle instead of kinking', () => {
  const { CONFIG, Ball } = load();
  const ball = new Ball({ width: 100000, height: 100000 });
  // already at 60 degrees, spinning flatter
  Object.assign(ball, { x: 50000, y: 50000, dx: 7.5 * Math.sin(Math.PI / 3), dy: -7.5 * Math.cos(Math.PI / 3), spin: CONFIG.spin.max * CONFIG.spin.direction });
  const heading = () => Math.atan2(ball.dx, -ball.dy);
  let last = heading();
  let lastTurn = Infinity;
  for (let i = 0; i < 200; i++) {
    ball.update();
    const turn = heading() - last;
    assert.ok(turn <= lastTurn + 1e-9, 'the turn shrinks smoothly');
    last = heading();
    lastTurn = turn;
  }

  // spin toward vertical is not slowed down
  Object.assign(ball, { dx: 7.5 * Math.sin(Math.PI / 3), dy: -7.5 * Math.cos(Math.PI / 3), spin: -CONFIG.spin.max * CONFIG.spin.direction });
  const before = heading();
  ball.update();
  assert.ok(near(before - heading(), CONFIG.spin.max), 'full turn back toward vertical');
});

test('the ball is drawn between ticks, so it moves smoothly on fast screens', () => {
  const { Ball } = load();
  const ball = new Ball({ width: 100000, height: 100000 });
  Object.assign(ball, { x: 500, y: 500, dx: 6, dy: -8 });
  ball.startTick();
  ball.update();
  const at = blend => {
    let spot;
    ball.draw({ ...createDrawingContext(), translate(x, y) { spot ??= [x, y]; } }, blend);
    return spot;
  };
  assert.deepEqual(at(0), [500, 500], 'blend 0: where the tick started');
  assert.deepEqual(at(0.5), [503, 496], 'halfway');
  assert.deepEqual(at(1), [506, 492], 'blend 1: where it is now');
  assert.equal(ball.x, 506, 'drawing does not move the ball');
});

test('a curve never flattens the ball into a sideways path', () => {
  const { CONFIG, Ball } = load();
  const ball = new Ball({ width: 100000, height: 100000 });
  Object.assign(ball, { x: 50000, y: 50000, dx: 9, dy: -4.4, spin: CONFIG.spin.max * CONFIG.spin.direction });

  for (let i = 0; i < 200; i++) {
    ball.update();
    assert.ok(Math.abs(ball.dy) >= Math.hypot(ball.dx, ball.dy) * CONFIG.spin.minVerticalRatio - 1e-9);
  }
});

test('wall, ceiling and brick bounces reverse the spin and weaken it', () => {
  const { CONFIG, Ball, Brick, Collision } = load();
  const { bounceFactor, decay } = CONFIG.spin;
  const ball = new Ball({ ...WORLD });

  Object.assign(ball, { x: 1, y: 200, dx: -5, dy: -3, spin: 0.04 });
  ball.update();
  assert.ok(ball.dx > 0, 'bounced off the left wall');
  assert.ok(near(ball.spin, -0.04 * decay * bounceFactor), 'reversed and weakened');

  Object.assign(ball, { x: WORLD.width - 1, y: 200, dx: 5, dy: -3, spin: 0.04 });
  ball.update();
  assert.ok(ball.spin < 0, 'right wall too');

  Object.assign(ball, { x: 300, y: 1, dx: 1, dy: -5, spin: 0.04 });
  ball.update();
  assert.ok(ball.spin < 0, 'and the ceiling');

  const brick = new Brick(100, 100, 60, 20, 'red', 3);
  Object.assign(ball, { x: 130, y: 125, dx: 0, dy: -5, spin: 0.04 });
  Collision.ballBricks(ball, [[brick]]);
  assert.ok(near(ball.spin, -0.04 * bounceFactor), 'a brick bounce as well');

  Object.assign(ball, { x: 300, y: 395, dx: 1, dy: 5, spin: 0.04 });
  Collision.ballBarrier(ball, 398);
  assert.ok(near(ball.spin, -0.04 * bounceFactor), 'and the barrier');
});

test('a ball without spin bounces off walls exactly as before', () => {
  const { Ball } = load();
  const ball = new Ball({ ...WORLD });
  Object.assign(ball, { x: 1, y: 200, dx: -5, dy: -3 });

  ball.update();

  assert.equal(ball.dx, 5);
  assert.equal(ball.dy, -3);
  assert.equal(ball.spin, 0);
});

test('the ball shows a marker line that turns with the spin', () => {
  const { CONFIG, Ball } = load();
  const ball = new Ball({ width: 100000, height: 100000 });
  Object.assign(ball, { x: 500, y: 500, dx: 0, dy: -5 });
  const lines = [];
  const ctx = { ...createDrawingContext(), lineTo(x, y) { lines.push([x, y]); } };

  ball.draw(ctx);
  assert.equal(lines.length, 1, 'one line from the center');
  assert.ok(near(Math.hypot(...lines[0]), ball.radius), 'to the edge');

  const still = ball.angle;
  ball.update();
  assert.equal(ball.angle, still, 'no spin, no turning');
  ball.spin = CONFIG.spin.max;
  ball.update();
  assert.ok(ball.angle > still, 'positive spin turns it clockwise');
});

test('more spin makes a bigger aura and a trail', () => {
  const { CONFIG, Ball } = load();
  const ball = new Ball({ ...WORLD });
  Object.assign(ball, { x: 100, y: 100 });
  for (let i = 0; i < 5; i++) ball.recordTrail();
  const radii = spin => {
    const result = [];
    ball.spin = spin;
    ball.draw({ ...createDrawingContext(), arc(x, y, r) { result.push(r); } });
    return result;
  };

  const none = radii(0);
  const weak = radii(CONFIG.spin.max * 0.2);
  const strong = radii(CONFIG.spin.max);
  assert.ok(weak.length > none.length, 'a spinning ball gets an aura and a trail');
  assert.ok(Math.max(...strong) > Math.max(...weak), 'and the aura grows with the spin');
});

test('a ball waiting on the paddle has no spin', () => {
  const exports = load();
  const game = createGame(exports);
  game.ball.spin = 0.02;
  game.ball.recordTrail();

  game.update(0);

  assert.equal(game.ball.spin, 0);
  assert.equal(game.ball.trail.length, 0);
});
