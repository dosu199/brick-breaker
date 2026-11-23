// Run-long upgrades the player picks between levels. They stack and reset
// only when a new run starts.
class Relics {
  pool: readonly RelicConfig[];
  owned: Partial<Record<RelicId, number>>;

  constructor(pool: readonly RelicConfig[] = CONFIG.relics.pool) {
    this.pool = pool;
    this.owned = {};
  }

  stacks(id: RelicId): number {
    return this.owned[id] ?? 0;
  }

  // Total effect of a relic: its configured value times how many are owned.
  bonus(id: RelicId): number {
    const relic = this.pool.find(r => r.id === id);
    return relic ? relic.value * this.stacks(id) : 0;
  }

  add(id: RelicId): void {
    this.owned[id] = this.stacks(id) + 1;
  }

  has(id: RelicId): boolean {
    return this.stacks(id) > 0;
  }

  static weight(relic: RelicConfig): number {
    return CONFIG.relics.rarity[relic.rarity ?? 'common']?.weight ?? 1;
  }

  // A relic is blocked when an owned relic lists it in `conflicts`.
  isBlocked(relic: RelicConfig): boolean {
    return this.pool.some(owned => this.has(owned.id) && owned.conflicts?.includes(relic.id));
  }

  // Up to `count` different relics that aren't maxed out or blocked yet,
  // drawn by rarity weight.
  offer(count: number = CONFIG.relics.choices, random: () => number = Math.random): RelicConfig[] {
    const available = this.pool.filter(r => this.stacks(r.id) < r.maxStacks && !this.isBlocked(r));
    const picked: RelicConfig[] = [];
    while (picked.length < count && available.length > 0) {
      const total = available.reduce((sum, r) => sum + Relics.weight(r), 0);
      let remaining = random() * total;
      let index = available.findIndex(r => (remaining -= Relics.weight(r)) < 0);
      if (index < 0) index = available.length - 1;
      picked.push(...available.splice(index, 1));
    }
    return picked;
  }

  // Owned relics in pool order, for the HUD.
  list(): OwnedRelic[] {
    return this.pool
      .filter(r => this.stacks(r.id) > 0 && r.id !== 'spareHeart')
      .map(r => ({ id: r.id, name: r.name, color: r.color, stacks: this.stacks(r.id) }));
  }
}
