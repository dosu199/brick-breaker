"use strict";
const Collision = {
    circleRect(circle, rect) {
        const closestX = Math.max(rect.x, Math.min(circle.x, rect.x + rect.width));
        const closestY = Math.max(rect.y, Math.min(circle.y, rect.y + rect.height));
        const distX = circle.x - closestX;
        const distY = circle.y - closestY;
        const overlaps = distX * distX + distY * distY < circle.radius * circle.radius;
        return overlaps ? { distX, distY } : null;
    },
    ballPaddle(ball, paddle) {
        const hit = ball.dy > 0 &&
            ball.y + ball.radius >= paddle.y &&
            ball.y - ball.radius <= paddle.y + paddle.height &&
            ball.x + ball.radius >= paddle.x &&
            ball.x - ball.radius <= paddle.x + paddle.width;
        if (!hit)
            return false;
        const paddleCenter = paddle.x + paddle.width / 2;
        const offset = Math.max(-1, Math.min(1, (ball.x - paddleCenter) / (paddle.width / 2)));
        // Where the ball lands sets the launch angle, and a moving paddle tilts
        // it the way CONFIG.spin.direction says: against the swipe by default,
        // so a right swipe sends the ball off to the left, where it keeps curving.
        const { maxBounceAngle } = CONFIG.ball;
        const { launchKick, fullSpeed, direction } = CONFIG.spin;
        const kick = direction * launchKick * Math.tanh((paddle.velocity ?? 0) / fullSpeed);
        const angle = Math.max(-maxBounceAngle, Math.min(maxBounceAngle, offset * maxBounceAngle + kick));
        const speed = Math.hypot(ball.dx, ball.dy);
        ball.dx = speed * Math.sin(angle);
        ball.dy = -speed * Math.cos(angle);
        ball.spinFromPaddle?.(paddle.velocity ?? 0);
        ball.y = paddle.y - ball.radius;
        return true;
    },
    ballBricks(ball, grid) {
        const hits = [];
        for (const row of grid) {
            for (const brick of row) {
                if (!brick?.alive)
                    continue;
                const overlap = this.circleRect(ball, brick);
                if (!overlap)
                    continue;
                // a Ricochet charge adds a point of damage and lets the ball smash
                // through a brick it breaks instead of bouncing
                const charged = !ball.fireball && ball.charges > 0;
                if (charged)
                    ball.charges--;
                const damage = brick.hit(ball.fireball ? brick.hitsLeft : ball.damage + (charged ? 1 : 0));
                hits.push({ brick, damage, destroyed: !brick.alive });
                if (ball.fireball || (charged && !brick.alive))
                    continue;
                if (Math.abs(overlap.distX) > Math.abs(overlap.distY)) {
                    ball.dx = -ball.dx;
                }
                else {
                    ball.dy = -ball.dy;
                }
                ball.bounceSpin(); // reverses and weakens the spin
                return hits;
            }
        }
        return hits;
    },
    ballBarrier(ball, barrierY) {
        if (ball.dy <= 0 || ball.y + ball.radius < barrierY)
            return false;
        ball.y = barrierY - ball.radius;
        ball.dy = -ball.dy;
        ball.bounceSpin();
        return true;
    },
    paddlePowerUp(powerUp, paddle) {
        return this.circleRect(powerUp, paddle) !== null;
    },
};
