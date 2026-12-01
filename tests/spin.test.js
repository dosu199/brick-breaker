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

test('a paddle hit spins the ball from the paddle speed, smoothly capped, replacing old spin', () => {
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

  assert.ok(near(hitWith(10), -max * Math.tanh(10 / fullSpeed)), 'rises smoothly with the paddle speed');
  assert.ok(hitWith(4) < -0.3 * max, 'even a gentle swipe gives a good share of the spin');
  assert.ok(hitWith(20) < hitWith(10) && hitWith(10) < hitWith(5), 'faster swipes spin more');
  assert.ok(hitWith(10) < 0, 'moving right spins it counter-clockwise');
  assert.ok(hitWith(-10) > 0, 'moving left spins it clockwise');
  assert.ok(near(hitWith(1000), -max), 'levels off at the maximum');
  assert.ok(near(hitWith(-1000), max));
  assert.equal(hitWith(0, max), 0, 'a still paddle clears old spin');
  assert.ok(near(hitWith(-10, -max), max * Math.tanh(10 / fullSpeed)), 'a swipe the other way overrides it');
});

test('a slow paddle bounces the ball by where it lands, a fast one sends it straight up', () => {
  const exports = load();
  const { CONFIG, Collision } = exports;
  const game = createGame(exports);
  game.input.launchRequested = true;
  game.update(0);
  const { paddle, ball } = game;
  const { spinLaunchSpeed } = CONFIG.spin;
  const { maxBounceAngle } = CONFIG.ball;
  const launch = (velocity, offset) => {
    paddle.velocity = velocity;
    Object.assign(ball, { x: paddle.x + paddle.width / 2 * (1 + offset), y: paddle.y - ball.radius + 1, dx: 0, dy: 3 });
    Collision.ballPaddle(ball, paddle);
    return Math.atan2(ball.dx, -ball.dy);
  };

  assert.ok(near(launch(0, 0), 0), 'a center hit goes straight up');
  assert.ok(near(launch(0, 1), maxBounceAngle), 'an edge hit goes off at the steepest angle');
  assert.ok(near(launch(spinLaunchSpeed, -0.5), -maxBounceAngle / 2), 'at the threshold the landing spot still counts');
  assert.ok(near(launch(spinLaunchSpeed + 0.1, 1), 0), 'above it the ball goes straight up');
  assert.ok(near(launch(-spinLaunchSpeed - 0.1, -1), 0), 'swiping either way');

  // through the real game loop: a right swipe sends it up and curves it left
  paddle.velocity = 20;
  Object.assign(ball, { x: paddle.x + paddle.width, y: paddle.y - ball.radius - 1, dx: 0, dy: 3, spin: 0 });
  game.moveBall(ball);
  assert.ok(ball.spin < 0);
  for (let i = 0; i < 20; i++) ball.update();
  assert.ok(ball.dx < 0, 'curves to the left');
});

test('spin turns the direction by the spin times the distance travelled, and never fades in flight', () => {
  const { CONFIG, Ball } = load();
  const ball = new Ball({ width: 100000, height: 100000 });
  const spin = -CONFIG.spin.max;
  Object.assign(ball, { x: 50000, y: 50000, dx: 0, dy: -10, spin });
  const heading = () => Math.atan2(ball.dx, -ball.dy);

  ball.update();
  assert.ok(near(heading(), spin * 10), 'counter-clockwise spin turns the heading counter-clockwise');
  assert.ok(near(Math.hypot(ball.dx, ball.dy), 10), 'speed is unchanged');

  for (let i = 0; i < 1000; i++) ball.update();
  assert.equal(ball.spin, spin, 'the spin is still all there');
});

test('the same spin flies the same curve at any ball speed', () => {
  const { CONFIG, Ball } = load();
  const headingAfter = (speedScale, distance) => {
    const ball = new Ball({ width: 100000, height: 100000 });
    Object.assign(ball, { x: 50000, y: 50000, dx: 0, dy: -10, spin: CONFIG.spin.max / 2, speedScale });
    const ticks = distance / (10 * speedScale);
    for (let i = 0; i < ticks; i++) ball.update();
    return Math.atan2(ball.dx, -ball.dy);
  };
  assert.ok(near(headingAfter(1, 300), headingAfter(1.5, 300)));
  assert.ok(near(headingAfter(1, 300), CONFIG.spin.max / 2 * 300), 'turned by spin x distance');
});

test('spin comes from how fast the paddle moves when it meets the ball, not from an earlier swipe', () => {
  const { Paddle, CONFIG } = load();
  const window = CONFIG.spin.paddleWindow;
  const ticks = (count, move) => Array(count).fill(move);
  const speedAfter = moves => {
    const paddle = new Paddle({ width: 4000, height: 400 });
    const input = { mouseX: 1000 };
    paddle.update(input);
    for (const move of moves) {
      input.mouseX += move;
      paddle.update(input);
    }
    return paddle.velocity;
  };

  const stillThenFast = speedAfter([...ticks(2 * window, 0), ...ticks(window, 30)]);
  const fastThenStopped = speedAfter([...ticks(2 * window, 30), ...ticks(window, 0)]);
  assert.equal(stillThenFast, 30, 'a swipe that has just started counts in full');
  assert.equal(fastThenStopped, 0, 'a swipe that has already stopped gives nothing');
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
  const { paddleWindow } = load().CONFIG.spin;
  for (const v of seen) assert.ok(Math.abs(v - 10) <= 20 / (2 * paddleWindow) + 1e-9, `steady near 10, got ${v}`);
});

test('even full spin bends the ball into a wall instead of looping it back to the paddle', () => {
  const { Ball, Collision } = load();
  const field = { width: 800, height: 960 };
  const paddle = { x: 350, y: 938, width: 100, height: 12, velocity: 1000 };
  const ball = new Ball(field);
  Object.assign(ball, { x: 400, y: paddle.y - ball.radius + 1, dx: 0, dy: 10 });
  Collision.ballPaddle(ball, paddle);
  const spin = ball.spin;
  assert.ok(spin < 0, 'a right swipe spins it counter-clockwise');

  for (let i = 0; i < 300 && ball.spin === spin && !(ball.dy > 0 && ball.y >= paddle.y); i++) ball.update();
  assert.notEqual(ball.spin, spin, 'it hits a wall before it could come back down');
  assert.ok(ball.y < paddle.y);
});

test('a slow swipe still gets the ball up to the bricks', () => {
  const { CONFIG, Ball, Collision } = load();
  const field = { width: 800, height: 960 };
  const paddle = { x: 350, y: 938, width: 100, height: 12, velocity: 8 };
  const ball = new Ball(field);
  Object.assign(ball, { x: 400, y: paddle.y - ball.radius + 1, dx: 0, dy: 10 });
  Collision.ballPaddle(ball, paddle);
  const bricksEnd = field.height - paddle.height - CONFIG.paddle.bottomMargin - CONFIG.bricks.minPaddleGap;
  for (let i = 0; i < 200 && ball.y > bricksEnd; i++) ball.update();
  assert.ok(ball.y <= bricksEnd);
  assert.ok(ball.x < 400, 'curving left on the way');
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

test('a ball whose spin runs out at a bounce is turned away from a flat path', () => {
  const { CONFIG, Ball } = load();
  const ball = new Ball({ ...WORLD });
  // flying almost flat to the left, with spin a bounce will wipe out
  Object.assign(ball, { x: 2, y: 200, dx: -10, dy: -0.5, spin: CONFIG.spin.minSpin * 1.1 });
  ball.update();
  assert.equal(ball.spin, 0);
  assert.ok(ball.dx > 0, 'bounced off the wall');
  assert.ok(Math.abs(ball.dy) >= Math.hypot(ball.dx, ball.dy) * CONFIG.spin.minVerticalRatio - 1e-9, 'and steep enough');

  // while it still spins, it may fly flat, since the spin keeps turning it
  Object.assign(ball, { x: 300, y: 200, dx: 10, dy: -0.1, spin: CONFIG.spin.max });
  ball.update();
  assert.ok(Math.abs(ball.dy) < Math.hypot(ball.dx, ball.dy) * CONFIG.spin.minVerticalRatio);
});

test('a bounce weakens the spin but keeps its direction', () => {
  const { CONFIG, Ball, Brick, Collision } = load();
  const { bounceFactor, max } = CONFIG.spin;
  const ball = new Ball({ ...WORLD });

  Object.assign(ball, { x: 1, y: 200, dx: -5, dy: -3, spin: -max });
  ball.update();
  assert.ok(ball.dx > 0, 'bounced off the left wall');
  assert.ok(near(ball.spin, -max * bounceFactor), 'weakened, still counter-clockwise');

  Object.assign(ball, { x: WORLD.width - 1, y: 200, dx: 5, dy: -3, spin: max });
  ball.update();
  assert.ok(near(ball.spin, max * bounceFactor), 'right wall too');

  Object.assign(ball, { x: 300, y: 1, dx: 1, dy: -5, spin: max });
  ball.update();
  assert.ok(near(ball.spin, max * bounceFactor), 'and the ceiling');

  const brick = new Brick(100, 100, 60, 20, 'red', 3);
  Object.assign(ball, { x: 130, y: 125, dx: 0, dy: -5, spin: max });
  Collision.ballBricks(ball, [[brick]]);
  assert.ok(near(ball.spin, max * bounceFactor), 'a brick bounce as well');

  Object.assign(ball, { x: 300, y: 395, dx: 1, dy: 5, spin: max });
  Collision.ballBarrier(ball, 398);
  assert.ok(near(ball.spin, max * bounceFactor), 'and the barrier');
});

test('a spinning ball is pushed along the surface it bounces off, the way its surface turns', () => {
  const { CONFIG, Ball } = load();
  const { max, bounceKick } = CONFIG.spin;
  // the ball has already been reflected and is moving away from the surface
  const bounce = (dx, dy, spin, nx, ny) => {
    const ball = new Ball({ ...WORLD });
    Object.assign(ball, { dx, dy, spin });
    ball.bounceSpin(nx, ny);
    assert.ok(near(Math.hypot(ball.dx, ball.dy), Math.hypot(dx, dy)), 'speed is unchanged');
    return ball;
  };

  // A counter-clockwise ball's left side moves down, so the left wall pushes it up.
  let ball = bounce(5, -5, -max, 1, 0);
  assert.ok(ball.dx > 0 && -ball.dy / ball.dx > 1, 'leaves the left wall steeper, going up');
  const speed = Math.hypot(5, 5);
  const up = 5 + bounceKick * speed;
  assert.ok(near(-ball.dy / ball.dx, up / 5), 'pushed by bounceKick x speed at full spin');

  ball = bounce(5, -5, max, 1, 0);
  assert.ok(-ball.dy / ball.dx < 1, 'a clockwise ball is pushed down instead');

  ball = bounce(-5, -5, -max, -1, 0);
  assert.ok(-ball.dy / -ball.dx < 1, 'the right wall pushes a counter-clockwise ball down');

  ball = bounce(0, 5, -max, 0, 1);
  assert.ok(ball.dx > 0, 'the ceiling pushes a counter-clockwise ball right');

  ball = bounce(0, -5, -max, 0, -1);
  assert.ok(ball.dx < 0, 'a floor, like the barrier, pushes it left');

  ball = bounce(5, -5, -max / 2, 1, 0);
  assert.ok(-ball.dy / ball.dx < up / 5, 'less spin, smaller push');
});

test('a ball spinning into the side wall climbs it instead of curling back down', () => {
  const { CONFIG, Ball, Collision } = load();
  const field = { width: 800, height: 960 };
  const paddle = { x: 150, y: 938, width: 100, height: 12, velocity: 14 };
  const ball = new Ball(field);
  Object.assign(ball, { x: 200, y: paddle.y - ball.radius + 1, dx: 0, dy: 10 });
  Collision.ballPaddle(ball, paddle);
  const bricksEnd = field.height - paddle.height - CONFIG.paddle.bottomMargin - CONFIG.bricks.minPaddleGap;

  let bounced = false;
  for (let i = 0; i < 300 && ball.y > bricksEnd; i++) {
    ball.update();
    if (ball.dx > 0) bounced = true;
    assert.ok(ball.dy < 0, 'never turns down');
  }
  assert.ok(bounced, 'it hit the left wall');
  assert.ok(ball.y <= bricksEnd, 'and still reached the bricks');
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

test('the marker turns about 11 times a second at full spin, whatever the ball speed', () => {
  const { CONFIG, Ball } = load();
  const turnsPerSecond = (spin, speedScale) => {
    const ball = new Ball({ width: 100000, height: 100000 });
    Object.assign(ball, { x: 50000, y: 50000, dx: 0, dy: -10, spin, speedScale });
    const start = ball.angle;
    for (let i = 0; i < 60; i++) ball.update();
    return (ball.angle - start) / (2 * Math.PI);
  };
  const { max, visualTurn } = CONFIG.spin;
  assert.ok(near(turnsPerSecond(max, 1), visualTurn * 60 / (2 * Math.PI)), 'full spin');
  assert.ok(turnsPerSecond(max, 1) > 10);
  assert.ok(near(turnsPerSecond(max, 1.5), turnsPerSecond(max, 1)), 'a faster ball turns it just as fast');
  assert.ok(near(turnsPerSecond(max / 4, 1), turnsPerSecond(max, 1) / 4), 'a quarter of the spin turns it a quarter as fast');
  assert.ok(turnsPerSecond(-max, 1) < 0, 'counter-clockwise spin turns it the other way');
});

test('a paddle hit shows how much spin it gave above the paddle', () => {
  const exports = load();
  const game = createGame(exports);
  game.input.launchRequested = true;
  game.update(0);
  const { paddle, ball } = game;
  paddle.velocity = 20;
  Object.assign(ball, { x: paddle.x + paddle.width / 2, y: paddle.y - ball.radius - 1, dx: 0, dy: 3, spin: 0 });
  game.moveBall(ball);

  assert.equal(game.spinHit.paddleSpeed, 20);
  assert.equal(game.spinHit.strength, ball.spinStrength());
  const texts = [];
  game.ctx = { ...createDrawingContext(), fillText(text) { texts.push(text); } };
  game.drawSpinReadout();
  assert.ok(texts.includes(`SPIN ${Math.round(ball.spinStrength() * 100)}%`));
  assert.ok(texts.includes('paddle speed 20.0'));

  texts.length = 0;
  game.now += exports.CONFIG.spin.readoutMs;
  game.drawSpinReadout();
  assert.equal(texts.length, 0, 'and fades out');
});

test('a spinning marker is drawn with a wedge over the angle it swept in the last tick', () => {
  const { CONFIG, Ball } = load();
  const ball = new Ball({ width: 100000, height: 100000 });
  Object.assign(ball, { x: 500, y: 500, dx: 0, dy: -5 });
  const wedges = spin => {
    const found = [];
    ball.spin = spin;
    ball.drawMarker({ ...createDrawingContext(), arc(x, y, r, start, end, anticlockwise) {
      if (r === ball.radius) found.push({ start, end, anticlockwise });
    } });
    return found;
  };

  assert.equal(wedges(0).length, 0, 'no spin, no wedge');
  const { max, visualTurn } = CONFIG.spin;
  const [clockwise] = wedges(max);
  assert.ok(near(clockwise.end - clockwise.start, visualTurn), 'full spin sweeps a full tick of turn');
  assert.equal(clockwise.anticlockwise, false);
  const [counter] = wedges(-max / 2);
  assert.ok(near(counter.start - counter.end, visualTurn / 2), 'half the spin, half the wedge');
  assert.equal(counter.anticlockwise, true, 'drawn the way it turns');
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

// One ball flying up into the bottom row of bricks, spinning at `strength`
// (a share of the max). Returns how many bricks that one tick broke.
function blastSetup(strength) {
  const exports = load();
  const { CONFIG } = exports;
  const game = createGame(exports);
  game.input.launchRequested = true;
  game.update(0);
  const bricks = game.bricks.grid.flat().filter(Boolean);
  const bottom = Math.max(...bricks.map(b => b.y));
  const row = bricks.filter(b => b.y === bottom);
  const target = row[Math.floor(row.length / 2)];
  const ball = game.ball;
  Object.assign(ball, {
    x: target.x + target.width / 2,
    y: target.y + target.height + ball.radius - 1,
    dx: 0, dy: -4, spin: -CONFIG.spin.max * strength,
  });
  const total = game.bricks.remaining();
  game.moveBall(ball);
  return { target, broken: total - game.bricks.remaining() };
}

test('a spinning ball that hits a brick explodes and breaks the bricks around it', () => {
  const { target, broken } = blastSetup(1);
  assert.equal(target.alive, false, 'the brick it hit breaks');
  assert.ok(broken > 1, 'and the blast takes others with it');
});

test('more spin makes a bigger blast', () => {
  const weak = blastSetup(0.3).broken;
  const strong = blastSetup(1).broken;
  assert.ok(strong > weak, `full spin broke ${strong} bricks, 30% spin ${weak}`);
});

test('weak spin or no spin does not explode', () => {
  const { CONFIG } = load();
  assert.equal(blastSetup(0).broken, 1);
  assert.equal(blastSetup(CONFIG.spin.blast.minStrength * 0.9).broken, 1);
});
