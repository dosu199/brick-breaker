"use strict";
class Ball {
    constructor(world) {
        this.world = world;
        this.radius = CONFIG.ball.radius;
        this.x = 0;
        this.y = 0;
        this.dx = 0;
        this.dy = 0;
        this.speed = CONFIG.ball.speed;
        this.speedScale = 1;
        this.fireball = false;
        this.damage = 1;
        // Ricochet: wall bounces store charges up to `maxCharges`
        this.charges = 0;
        this.maxCharges = 0;
        this.spin = 0;
        // which way the marker line on the ball points; spin turns it
        this.angle = -Math.PI / 2;
        this.prevX = 0;
        this.prevY = 0;
        this.prevAngle = this.angle;
        this.trail = [];
    }
    // A second ball at the same spot, turned by `angle` either way. The turn
    // that keeps it moving more vertically wins, so it can't end up sliding
    // sideways forever.
    split(angle) {
        const copy = new Ball(this.world);
        Object.assign(copy, {
            x: this.x, y: this.y, speed: this.speed, speedScale: this.speedScale,
            fireball: this.fireball, damage: this.damage, maxCharges: this.maxCharges, spin: this.spin, angle: this.angle,
            prevX: this.x, prevY: this.y, prevAngle: this.angle,
        });
        const turned = [angle, -angle].map(a => ({
            dx: this.dx * Math.cos(a) - this.dy * Math.sin(a),
            dy: this.dx * Math.sin(a) + this.dy * Math.cos(a),
        }));
        Object.assign(copy, Math.abs(turned[0].dy) >= Math.abs(turned[1].dy) ? turned[0] : turned[1]);
        return copy;
    }
    charge() {
        if (this.charges < this.maxCharges)
            this.charges++;
    }
    reset(paddle) {
        this.x = paddle.x + paddle.width / 2;
        this.y = paddle.y - this.radius;
        // launch straight up, at the same speed the old diagonal launch had
        this.dx = 0;
        this.dy = -Math.hypot(this.speed, this.speed);
        this.spin = 0;
        this.trail = [];
        this.startTick();
    }
    // Remembers where the tick starts, so drawing can blend toward the new spot.
    startTick() {
        this.prevX = this.x;
        this.prevY = this.y;
        this.prevAngle = this.angle;
    }
    // A paddle hit sets the spin from the paddle's speed and replaces any old
    // spin. A paddle moving right spins the ball counter-clockwise, which is
    // negative spin. A still paddle clears the spin.
    spinFromPaddle(paddleVelocity) {
        const { fullSpeed, max } = CONFIG.spin;
        this.spin = -Math.sign(paddleVelocity) * max * Math.tanh((paddleVelocity / fullSpeed) ** 2);
        if (Math.abs(this.spin) < CONFIG.spin.minSpin)
            this.spin = 0;
    }
    // Called after a bounce off a surface, once the ball has been reflected.
    // `nx`, `ny` point from the surface toward the ball, for example (1, 0) for
    // the left wall. The spinning ball rubs on the surface, and the friction
    // pushes it along the surface. A counter-clockwise ball's left side moves
    // down, so the left wall pushes it up and it climbs the wall. The friction
    // also weakens the spin, but the ball keeps spinning the same way.
    bounceSpin(nx, ny) {
        if (this.spin === 0)
            return;
        const speed = Math.hypot(this.dx, this.dy);
        const push = -(this.spin / CONFIG.spin.max) * CONFIG.spin.bounceKick * speed;
        const dx = this.dx + push * ny;
        const dy = this.dy - push * nx;
        const scale = speed / Math.hypot(dx, dy);
        this.dx = dx * scale;
        this.dy = dy * scale;
        this.spin *= CONFIG.spin.bounceFactor;
        if (Math.abs(this.spin) >= CONFIG.spin.minSpin)
            return;
        this.spin = 0;
        this.keepVertical();
    }
    rotate(angle) {
        const cos = Math.cos(angle);
        const sin = Math.sin(angle);
        [this.dx, this.dy] = [this.dx * cos - this.dy * sin, this.dx * sin + this.dy * cos];
    }
    // One integration step. The direction turns by the spin times the distance
    // the ball moves, at constant speed. The spin itself stays the same until
    // the ball bounces off something.
    applySpin(step) {
        if (this.spin === 0)
            return;
        this.rotate(this.spin * this.distancePerTick() * step);
        this.angle += (this.spin / CONFIG.spin.max) * CONFIG.spin.visualTurn * step;
    }
    // how strong the spin is, from 0 to 1
    spinStrength() {
        return Math.min(1, Math.abs(this.spin) / CONFIG.spin.max);
    }
    // Turns a ball that has lost its spin away from a flat, endless sideways rally.
    keepVertical() {
        const speed = Math.hypot(this.dx, this.dy);
        const minDy = speed * CONFIG.spin.minVerticalRatio;
        if (Math.abs(this.dy) >= minDy)
            return;
        this.dy = (Math.sign(this.dy) || -1) * minDy;
        this.dx = (Math.sign(this.dx) || 1) * Math.sqrt(speed * speed - minDy * minDy);
    }
    recordTrail() {
        this.trail.push({ x: this.x, y: this.y });
        if (this.trail.length > CONFIG.spin.trailLength)
            this.trail.shift();
    }
    distancePerTick() {
        return Math.hypot(this.dx, this.dy) * this.speedScale;
    }
    update(step = 1) {
        this.applySpin(step);
        this.x += this.dx * this.speedScale * step;
        this.y += this.dy * this.speedScale * step;
        const maxX = this.world.width - this.radius;
        if (this.x < this.radius) {
            this.x = this.radius;
            this.dx = Math.abs(this.dx);
            this.charge();
            this.bounceSpin(1, 0);
        }
        else if (this.x > maxX) {
            this.x = maxX;
            this.dx = -Math.abs(this.dx);
            this.charge();
            this.bounceSpin(-1, 0);
        }
        if (this.y < this.radius) {
            this.y = this.radius;
            this.dy = Math.abs(this.dy);
            this.charge();
            this.bounceSpin(0, 1);
        }
    }
    isBelowScreen() {
        return this.y - this.radius > this.world.height;
    }
    // `blend` is how far the frame is between the last tick and the next, from
    // 0 to 1: the ball is drawn between where it was and where it is, so it
    // moves smoothly on screens faster than the 60 Hz game tick.
    draw(ctx, blend = 1) {
        const { glowBlur } = CONFIG.ball;
        const glowColor = this.fireball ? CONFIG.ball.fireballGlowColor : CONFIG.ball.glowColor;
        const image = Assets.get(this.fireball ? CONFIG.ball.fireballImage : CONFIG.ball.image);
        const scale = this.fireball && image ? CONFIG.ball.fireballSpriteScale : 1;
        const size = this.radius * 2 * scale;
        const key = `ball|${this.fireball ? 'fire' : 'normal'}|${image ? 'sprite' : 'shape'}`;
        if (this.spin !== 0)
            this.drawTrail(ctx);
        ctx.save();
        ctx.translate(this.prevX + (this.x - this.prevX) * blend, this.prevY + (this.y - this.prevY) * blend);
        const angle = this.angle;
        this.angle = this.prevAngle + (angle - this.prevAngle) * blend;
        if (this.spin !== 0)
            this.drawAura(ctx);
        ctx.save();
        if (this.fireball)
            ctx.rotate(Math.atan2(this.dy, this.dx));
        drawCached(ctx, key, -size / 2, -size / 2, size, size, glowBlur, (target, x, y) => withGlow(target, glowColor, glowBlur, () => this.paint(target, x, y, size, image)));
        ctx.restore();
        this.drawMarker(ctx);
        if (this.charges > 0)
            this.drawCharges(ctx);
        ctx.restore();
        this.angle = angle;
    }
    // A line from the center to the edge, so you can see the ball turn. A
    // spinning ball also gets a faded wedge over the angle the line swept in
    // the last tick, like a motion blur, so fast spin reads as a smooth blur
    // instead of a line jumping around.
    drawMarker(ctx) {
        ctx.save();
        if (this.spin !== 0) {
            const sweep = (this.spin / CONFIG.spin.max) * CONFIG.spin.visualTurn;
            ctx.fillStyle = CONFIG.spin.markerColor;
            ctx.globalAlpha = 0.35;
            ctx.beginPath();
            ctx.moveTo(0, 0);
            ctx.arc(0, 0, this.radius, this.angle - sweep, this.angle, sweep < 0);
            ctx.closePath();
            ctx.fill();
            ctx.globalAlpha = 1;
        }
        ctx.strokeStyle = CONFIG.spin.markerColor;
        ctx.lineWidth = Math.max(2, this.radius * 0.3);
        ctx.lineCap = 'round';
        ctx.beginPath();
        ctx.moveTo(0, 0);
        ctx.lineTo(Math.cos(this.angle) * this.radius, Math.sin(this.angle) * this.radius);
        ctx.stroke();
        ctx.restore();
    }
    // A glow and two swirling arcs that grow with the spin and turn with the ball,
    // so a strongly spinning ball looks more powerful.
    drawAura(ctx) {
        const strength = this.spinStrength();
        const radius = this.radius * (1.3 + 1.2 * strength);
        ctx.save();
        ctx.globalCompositeOperation = 'lighter';
        ctx.fillStyle = CONFIG.spin.auraColor;
        ctx.globalAlpha = 0.12 + 0.28 * strength;
        ctx.beginPath();
        ctx.arc(0, 0, radius, 0, Math.PI * 2);
        ctx.fill();
        ctx.strokeStyle = CONFIG.spin.auraColor;
        ctx.lineWidth = 1.5 + 2.5 * strength;
        ctx.lineCap = 'round';
        ctx.globalAlpha = 0.5 + 0.5 * strength;
        const sweep = 0.6 + 1.4 * strength;
        for (const offset of [0, Math.PI]) {
            const start = this.angle + offset;
            ctx.beginPath();
            if (this.spin > 0)
                ctx.arc(0, 0, radius, start - sweep, start);
            else
                ctx.arc(0, 0, radius, start, start + sweep);
            ctx.stroke();
        }
        ctx.restore();
    }
    // a fading tail that shows the curve; it dims as the spin fades
    drawTrail(ctx) {
        const strength = this.spinStrength();
        ctx.save();
        ctx.globalCompositeOperation = 'lighter';
        ctx.fillStyle = CONFIG.spin.trailColor;
        this.trail.forEach(({ x, y }, i) => {
            const age = (i + 1) / this.trail.length;
            ctx.globalAlpha = 0.45 * strength * age;
            ctx.beginPath();
            ctx.arc(x, y, this.radius * (0.35 + 0.5 * age), 0, Math.PI * 2);
            ctx.fill();
        });
        ctx.restore();
    }
    // one ring per stored Ricochet charge
    drawCharges(ctx) {
        ctx.strokeStyle = CONFIG.ball.chargeColor;
        ctx.lineWidth = 2;
        for (let i = 0; i < this.charges; i++) {
            ctx.globalAlpha = 0.9 - i * 0.35;
            ctx.beginPath();
            ctx.arc(0, 0, this.radius + 4 + i * 4, 0, Math.PI * 2);
            ctx.stroke();
        }
    }
    paint(ctx, x, y, size, image) {
        if (image) {
            ctx.drawImage(image, x, y, size, size);
            return;
        }
        ctx.fillStyle = this.fireball ? CONFIG.ball.fireballColor : CONFIG.ball.color;
        ctx.beginPath();
        ctx.arc(x + size / 2, y + size / 2, size / 2, 0, Math.PI * 2);
        ctx.fill();
    }
}
