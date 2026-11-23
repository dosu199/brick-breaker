// Shared types for the game. The game files are plain scripts that share
// globals, so these are global too. This file only describes types and
// compiles to nothing.

/** The play field size in game units (always CONFIG.view). */
interface World {
  width: number;
  height: number;
}

/** Anything the game draws on: the real canvas or a cached sprite. */
type DrawingContext = CanvasRenderingContext2D | OffscreenCanvasRenderingContext2D;

/** Paints a shape with its top-left corner at (x, y). */
type Painter = (ctx: DrawingContext, x: number, y: number) => void;

type PowerUpKind =
  | 'expand' | 'slow' | 'shrink' | 'fast' | 'magnet'
  | 'reverse' | 'fireball' | 'barrier' | 'extraLife';

type PowerUpRarity = 'common' | 'uncommon' | 'rare' | 'epic';

interface PowerUpType {
  type: PowerUpKind;
  rarity: PowerUpRarity;
  color: string;
  image: string;
  /** How long a timed power-up lasts; CONFIG.effects.durationMs when left out. */
  durationMs?: number;
}

type RelicId =
  | 'wide' | 'lucky' | 'heavy' | 'safetyNet' | 'longFuse' | 'greed' | 'steady'
  | 'spareHeart' | 'volatile' | 'splitter' | 'ricochet' | 'echo' | 'glassCannon';

type RelicRarity = 'common' | 'rare' | 'legendary';

interface RelicConfig {
  id: RelicId;
  name: string;
  description: string;
  /** Common when left out. */
  rarity?: RelicRarity;
  /** The effect of one stack. */
  value: number;
  maxStacks: number;
  color: string;
  /** Relics that aren't offered while this one is owned. */
  conflicts?: RelicId[];
}

/** An owned relic as the HUD lists it. */
interface OwnedRelic {
  id: RelicId;
  name: string;
  color: string;
  stacks: number;
}

interface LevelMap {
  name: string;
  /** `#` is a brick, `.` a gap, a digit an armored brick taking that many hits. */
  rows: string[];
}

/** One brick hit by a ball or an explosion. */
interface BrickHit {
  brick: Brick;
  damage: number;
  destroyed: boolean;
}

type GameState = 'ready' | 'playing' | 'upgrade' | 'won' | 'lost';

/** What the paddle reads from the mouse. */
interface PointerInput {
  mouseX: number;
}

/** What the game shows in the HUD next to the field. */
interface HudState {
  score: number;
  level: number;
  levelCount: number;
  levelName: string;
  lives: number;
  relics?: OwnedRelic[];
}

/** The HUD the game reports to; tests pass a stand-in. */
interface HudView {
  update(state: HudState): void;
}
