// The Life clock: which generation shows which time, and how to get there.
#pragma once
#include "pattern.h"

constexpr int DAY = 86400;                        // the pattern's period, in generations and in seconds

constexpr int MARK = 600;                         // how far apart the saved ones are

// The cells that are in one and not in the other
inline void difference(const Cells& a, const Cells& b, Cells& out) {
  const auto p = a.at.begin(), q = b.at.begin();
  out.n = std::set_symmetric_difference(p, p + a.n, q, q + b.n, out.at.begin()) - out.at.begin();
}

class LifeClock {
 public:
  LifeClock() : pattern(clockPattern()), rule(lifeLike("B3/S23")) { restart(); }
  void restart() { readRLE(pattern.rle, *now); generation = 0; }

  int generationAt(int secondOfDay) const { return (secondOfDay + DAY - pattern.start) % DAY; }

  // How many generations to run to show this time. If the clock is ahead by up to
  // two minutes, as when a slow correction arrives, it is 0: wait for the time to
  // catch up. Otherwise go the long way round, since Life can't run backward.
  // The first time, before anything is showing, there is nothing to wait for.
  int behind(int secondOfDay, bool first = false) const {
    const int d = (generationAt(secondOfDay) + DAY - generation) % DAY;
    return d > DAY - 120 && !first ? 0 : d;
  }
  // Before a long run: start from the last mark before this time, if that's nearer
  void skip(int secondOfDay) {
    const int there = generationAt(secondOfDay);
    if (behind(secondOfDay, true) <= there % MARK) return;
    now->n = 0;
    Cells change;
    for (generation = 0; generation <= there; generation += MARK) {
      readRLE(pattern.marks[generation / MARK], change);
      difference(*now, change, *next);
      std::swap(now, next);
    }
    generation -= MARK;
  }
  void tick() {
    step(*now, *next, rule);
    std::swap(now, next);
    generation = (generation + 1) % DAY;
  }
  const Cells& cells() const { return *now; }
  int generation = 0;

 private:
  const ClockPattern& pattern;
  Rule rule;
  Cells one, two;
  Cells *now = &one, *next = &two;
};
