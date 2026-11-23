class Paddle {
  world: World;
  width: number;
  height: number;
  x: number;
  color: string;
  reversed: boolean;
  velocity: number;
  private history: number[];

  constructor(world: World) {
    this.world = world;
    this.width = CONFIG.paddle.width;
    this.height = CONFIG.paddle.height;
    this.x = (world.width - this.width) / 2;
    this.color = CONFIG.paddle.color;
    this.reversed = false;
    // average movement per tick over the last few ticks; positive is to the right
    this.velocity = 0;
    this.history = [this.x];
  }

  get y(): number {
    return this.world.height - this.height - CONFIG.paddle.bottomMargin;
  }

  setScale(scale: number): void {
    this.width = CONFIG.paddle.width * scale;
  }

  update(input: PointerInput): void {
    const mouseX = this.reversed ? this.world.width - input.mouseX : input.mouseX;
    const maxX = this.world.width - this.width;
    const wantedX = mouseX - this.width / 2;
    this.x = Math.max(0, Math.min(maxX, wantedX));

    // Hitting a wall stops the paddle dead: it loses all its speed, and the
    // mouse position is pulled back to the wall so that any movement the other
    // way moves the paddle at once.
    if (wantedX !== this.x) {
      this.velocity = 0;
      this.history = [this.x];
      const center = this.x + this.width / 2;
      input.mouseX = this.reversed ? this.world.width - center : center;
      return;
    }

    // Averaged over a short window: mouse events and game ticks don't line up,
    // so a single tick's movement jumps around, and the same swipe would give
    // a different spin every time.
    this.history.push(this.x);
    if (this.history.length > CONFIG.spin.paddleWindow + 1) this.history.shift();
    this.velocity = (this.x - this.history[0]) / Math.max(1, this.history.length - 1);
  }

  draw(ctx: DrawingContext): void {
    const { glowBlur } = CONFIG.paddle;
    const glowColor = this.reversed ? CONFIG.paddle.reversedGlowColor : CONFIG.paddle.glowColor;
    const image = Assets.get(CONFIG.paddle.image);
    const key = `paddle|${glowColor}|${image ? 'sprite' : 'shape'}`;
    drawCached(ctx, key, this.x, this.y, this.width, this.height, glowBlur,
      (target, x, y) => withGlow(target, glowColor, glowBlur, () => this.paint(target, x, y, image)));
  }

  paint(ctx: DrawingContext, x: number, y: number, image: HTMLImageElement | null): void {
    if (image) {
      this.paintSprite(ctx, x, y, image);
      return;
    }

    ctx.fillStyle = this.color;
    ctx.beginPath();
    ctx.roundRect(x, y, this.width, this.height, this.height / 2);
    ctx.fill();
  }

  paintSprite(ctx: DrawingContext, x: number, y: number, image: HTMLImageElement): void {
    const srcW = image.naturalWidth;
    const srcH = image.naturalHeight;
    const srcCap = srcH;
    const cap = this.height;
    const middle = this.width - 2 * cap;

    ctx.drawImage(image, 0, 0, srcCap, srcH, x, y, cap, this.height);
    ctx.drawImage(image, srcCap, 0, srcW - 2 * srcCap, srcH, x + cap, y, middle, this.height);
    ctx.drawImage(image, srcW - srcCap, 0, srcCap, srcH, x + cap + middle, y, cap, this.height);
  }
}
