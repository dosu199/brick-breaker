#pragma once

#include <array>
#include <functional>
#include <vector>

#include "config.h"

using config::relics::Relic;

// Port of src/relics.ts: run-long upgrades the player picks between levels.
// They stack and reset only when a new run starts.
struct Relics {
  std::array<int, config::relicCount> owned{};

  int stacks(RelicId id) const { return owned[static_cast<int>(id)]; }
  // Total effect of a relic: its configured value times how many are owned.
  float bonus(RelicId id) const { return config::relics::get(id).value * static_cast<float>(stacks(id)); }
  void add(RelicId id) { ++owned[static_cast<int>(id)]; }
  bool has(RelicId id) const { return stacks(id) > 0; }

  static float weight(const Relic& relic) { return config::relics::rarity[static_cast<int>(relic.rarity)].weight; }
  // A relic is blocked when an owned relic lists it in `conflicts`.
  bool isBlocked(const Relic& relic) const;

  // Up to `count` different relics that aren't maxed out or blocked yet,
  // drawn by rarity weight. `random` returns a number in [0, 1).
  std::vector<const Relic*> offer(int count, const std::function<float()>& random) const;

  // Owned relics in pool order, for the side panel (Spare Heart is instant, so not listed).
  std::vector<const Relic*> list() const;
};
