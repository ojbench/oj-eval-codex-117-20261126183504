#include "../src.hpp"
#include <cassert>
#include <cstdio>
#include <cstdint>

namespace {
constexpr int pages = 19;
constexpr int steps = 2000;
std::size_t history[pages][steps];
int visits[pages];
bool present[pages];
std::uint32_t seed = 117;
unsigned Random() {
  seed ^= seed << 13;
  seed ^= seed >> 17;
  seed ^= seed << 5;
  return seed;
}
std::size_t Id(int page) {
  return page == 0 ? ReplacementManager::npos
                   : static_cast<std::size_t>(page) * 1000000007;
}
int Victim(int policy, int k) {
  int best = -1;
  for (int page = 0; page < pages; ++page) {
    if (!present[page]) continue;
    if (best == -1) {
      best = page;
      continue;
    }
    std::size_t a, b;
    if (policy == 1) {
      a = history[page][0];
      b = history[best][0];
    } else if (policy == 4) {
      bool short_a = visits[page] < k, short_b = visits[best] < k;
      if (short_a != short_b) {
        if (short_a) best = page;
        continue;
      }
      a = history[page][short_a ? 0 : visits[page] - k];
      b = history[best][short_b ? 0 : visits[best] - k];
    } else {
      a = history[page][visits[page] - 1];
      b = history[best][visits[best] - 1];
    }
    if (policy == 3 ? a > b : a < b) best = page;
  }
  return best;
}
}

int main() {
  for (int trial = 0; trial < 300; ++trial) {
    int capacity = 1 + Random() % 15;
    int k = 1 + Random() % 25;
    int default_policy = 1 + Random() % 4;
    ReplacementManager cache(capacity, k,
                             static_cast<ReplacementPolicy>(default_policy));
    for (int p = 0; p < pages; ++p) present[p] = false;
    int size = 0;
    for (int time = 0; time < steps; ++time) {
      int page = Random() % pages;
      int policy = Random() % 5;
      int effective = policy == 0 ? default_policy : policy;
      switch (Random() % 7) {
      case 0:
        default_policy = 1 + Random() % 4;
        cache.SwitchDefaultPolicy(static_cast<ReplacementPolicy>(default_policy));
        break;
      case 1:
        assert(cache.RemovePage(Id(page)) == present[page]);
        if (present[page]) --size;
        present[page] = false;
        break;
      default:
        std::size_t expected = ReplacementManager::npos;
        if (!present[page]) {
          if (size == capacity) {
            int victim = Victim(effective, k);
            expected = Id(victim);
            present[victim] = false;
            --size;
          }
          present[page] = true;
          visits[page] = 0;
          ++size;
        }
        history[page][visits[page]++] = time;
        std::size_t evicted = 42;
        cache.Visit(Id(page), evicted, static_cast<ReplacementPolicy>(policy));
        assert(evicted == expected);
      }
      assert(cache.Size() == static_cast<std::size_t>(size));
      assert(cache.Full() == (size == capacity));
      assert(cache.Empty() == (size == 0));
      for (int p = 0; p <= 4; ++p) {
        std::size_t expected = size == capacity
            ? Id(Victim(p == 0 ? default_policy : p, k))
            : ReplacementManager::npos;
        assert(cache.TryEvict(static_cast<ReplacementPolicy>(p)) == expected);
      }
    }
  }
  ReplacementManager empty(0, 1, ReplacementPolicy::kFIFO);
  std::size_t evicted;
  empty.Visit(1, evicted);
  assert(empty.Empty() && empty.Full());
  assert(evicted == ReplacementManager::npos);
  std::puts("Passed 600000 randomized operations and zero-capacity checks.");
}
