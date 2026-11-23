"use strict";
class Input {
    constructor(canvas, world) {
        this.mouseX = world.width / 2;
        this.launchRequested = false;
        this.choiceRequested = null;
        // While the mouse is captured (pointer lock) the paddle follows raw mouse
        // movement, so pushing past a wall is simply lost and moving back works at
        // once. Otherwise it follows the cursor's position over the field.
        window.addEventListener('mousemove', (e) => {
            const unitsPerPixel = world.width / canvas.clientWidth;
            if (typeof document !== 'undefined' && document.pointerLockElement === canvas) {
                this.mouseX = Math.max(0, Math.min(world.width, this.mouseX + e.movementX * unitsPerPixel));
                return;
            }
            const rect = canvas.getBoundingClientRect();
            this.mouseX = (e.clientX - rect.left - canvas.clientLeft) * unitsPerPixel;
        });
        // clicking the field captures the mouse; Esc releases it
        canvas.addEventListener('mousedown', () => {
            this.launchRequested = true;
            if (typeof document !== 'undefined' && document.pointerLockElement !== canvas) {
                canvas.requestPointerLock?.();
            }
        });
        // number keys pick an upgrade card: 1 is the first card
        window.addEventListener('keydown', (e) => {
            if (e.key >= '1' && e.key <= '9')
                this.choiceRequested = Number(e.key) - 1;
        });
    }
    consumeLaunch() {
        const requested = this.launchRequested;
        this.launchRequested = false;
        return requested;
    }
    consumeChoice() {
        const choice = this.choiceRequested;
        this.choiceRequested = null;
        return choice;
    }
}
