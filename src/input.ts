class Input {
  /** Where the paddle should be, in game units. */
  mouseX: number;
  launchRequested: boolean;
  /** A card picked with a number key: 0 is the first card. */
  choiceRequested: number | null;

  constructor(canvas: HTMLCanvasElement, world: World) {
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
      if (e.key >= '1' && e.key <= '9') this.choiceRequested = Number(e.key) - 1;
    });
  }

  consumeLaunch(): boolean {
    const requested = this.launchRequested;
    this.launchRequested = false;
    return requested;
  }

  consumeChoice(): number | null {
    const choice = this.choiceRequested;
    this.choiceRequested = null;
    return choice;
  }
}
