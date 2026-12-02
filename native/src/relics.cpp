#include "relics.h"

bool Relics::isBlocked(const Relic& relic) const {
  for (const Relic& r : config::relics::pool) {
    if (has(r.id) && r.conflicts == relic.id) return true;
  }
  return false;
}

std::vector<const Relic*> Relics::offer(int count, const std::function<float()>& random) const {
  std::vector<const Relic*> available;
  for (const Relic& r : config::relics::pool) {
    if (stacks(r.id) < r.maxStacks && !isBlocked(r)) available.push_back(&r);
  }

  std::vector<const Relic*> picked;
  while (static_cast<int>(picked.size()) < count && !available.empty()) {
    float total = 0;
    for (const Relic* r : available) total += weight(*r);
    float remaining = random() * total;
    size_t index = available.size() - 1;
    for (size_t i = 0; i < available.size(); ++i) {
      remaining -= weight(*available[i]);
      if (remaining < 0) {
        index = i;
        break;
      }
    }
    picked.push_back(available[index]);
    available.erase(available.begin() + static_cast<std::ptrdiff_t>(index));
  }
  return picked;
}

std::vector<const Relic*> Relics::list() const {
  std::vector<const Relic*> result;
  for (const Relic& r : config::relics::pool) {
    if (has(r.id) && r.id != RelicId::SpareHeart) result.push_back(&r);
  }
  return result;
}
