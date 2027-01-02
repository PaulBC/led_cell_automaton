// The board as a list of its live cells, in row-major order. To use this one, build with -DCELL_LIST.
//
// It does the same as grid.h, and passes over empty space without looking at it. That wins on a big board
// that's mostly empty. On one as small as this, a grid is as fast once about 5% of the cells are live, and
// it takes less memory, because a list needs room for every cell to be live.
#pragma once
#include "grid.h"

class CellList {
 public:
  void clear() { n = 0; }
  int get(int x, int y) const {
    const int k = find(y * W + x);
    return k < n && at[k] == y * W + x ? color[k] : 0;
  }
  void set(int x, int y, int c) {
    const int cell = y * W + x, k = find(cell);
    const bool there = k < n && at[k] == cell;
    if (c && !there) {                            // make a gap
      std::copy_backward(at.begin() + k, at.begin() + n, at.begin() + n + 1);
      std::copy_backward(color.begin() + k, color.begin() + n, color.begin() + n + 1);
      n++;
    } else if (!c && there) {                     // close it up
      std::copy(at.begin() + k + 1, at.begin() + n, at.begin() + k);
      std::copy(color.begin() + k + 1, color.begin() + n, color.begin() + k);
      n--;
    }
    if (c) { at[k] = cell; color[k] = c; }
  }

  int count() const { return n; }
  bool colored() const { return std::any_of(color.begin(), color.begin() + n, [](int c) { return c > 1; }); }
  bool operator==(const CellList& b) const {
    return n == b.n && std::equal(at.begin(), at.begin() + n, b.at.begin()) && std::equal(color.begin(), color.begin() + n, b.color.begin());
  }
  template <class F>
  void forEach(F f) const { for (int k = 0; k < n; k++) f(at[k] % W, at[k] / W, color[k]); }

  // For the steps below. add() puts a cell of color 1 at the end, whatever the order.
  int size() const { return n; }
  int cell(int k) const { return at[k]; }         // y * W + x
  void add(int x, int y) { color[n] = 1; at[n++] = y * W + x; }
  void sort() { std::sort(at.begin(), at.begin() + n); }           // only when they're all color 1

 private:
  int find(int cell) const {
    if (!n || at[n - 1] < cell) return n;         // past the end, as when they come in order
    return std::lower_bound(at.begin(), at.begin() + n, cell) - at.begin();
  }
  int n = 0;
  std::vector<uint16_t> at = std::vector<uint16_t>(W * H);
  std::vector<uint8_t> color = std::vector<uint8_t>(W * H);
};

// One row of the list, moved one column right, with a copy of each end cell past the
// other end so that the edges join up. It finishes with a column that is never reached.
struct RowReader {
  uint8_t x[MAX_W + 3];
  int i = 0;
  void load(const CellList& c, int from, int to) {
    int n = 0;
    i = 0;
    if (to > from && c.cell(to - 1) % W == W - 1) x[n++] = 0;
    for (int k = from; k < to; k++) x[n++] = c.cell(k) % W + 1;
    if (to > from && c.cell(from) % W == 0) x[n++] = W + 1;
    x[n] = 255;
  }
  int next() const { return x[i]; }
  int take(int column) { return x[i] == column ? (i++, 1) : 0; }
};

// Slide a 3 by 3 window along three rows at a time, skipping the empty stretches.
inline void step(const CellList& a, CellList& b, const Rule& rule) {
  int start[MAX_H + 1];
  for (int y = 0, k = 0; y <= H; y++) {
    while (k < a.size() && a.cell(k) < y * W) k++;
    start[y] = k;
  }
  b.clear();
  for (int y = 0; y < H; y++) {
    const int up = (y + H - 1) % H, down = (y + 1) % H;
    if (start[y] == start[y + 1] && start[up] == start[up + 1] && start[down] == start[down + 1]) continue;
    RowReader top, mid, low;
    top.load(a, start[up], start[up + 1]);
    mid.load(a, start[y], start[y + 1]);
    low.load(a, start[down], start[down + 1]);
    int window = 0;
    for (int x = 0; x <= W + 1; x++) {            // x is the column coming into the window
      if (!window) x = std::min({top.next(), mid.next(), low.next()});
      if (x > W + 1) break;
      const int t = top.take(x), m = mid.take(x), l = low.take(x);
      window = (window << 3 | t << 2 | m << 1 | l) & 511;
      if (rule.live[window] && x >= 2) b.add(x - 2, y);      // the middle of the window
    }
  }
}

inline void step(const CellList& a, CellList& b, const BlockRule& rule, uint32_t generation) {
  const int odd = generation & 1;
  uint8_t block[MAX_H / 2][MAX_W / 2] = {};
  for (int k = 0; k < a.size(); k++) {
    const int x = (a.cell(k) % W + W - odd) % W, y = (a.cell(k) / W + H - odd) % H;
    block[y / 2][x / 2] |= 1 << (x % 2 + 2 * (y % 2));
  }
  b.clear();
  for (int y = 0; y < H; y += 2)
    for (int x = 0; x < W; x += 2) {
      const int to = rule.to[odd][block[y / 2][x / 2]];
      for (int i = 0; i < 4; i++)
        if (to >> i & 1) b.add((x + odd + i % 2) % W, (y + odd + i / 2) % H);
    }
  b.sort();
}

// With more states, it's done on a grid
inline void step(const CellList& a, CellList& b, StatesRule& rule) {
  Grid from, to;
  a.forEach([&](int x, int y, int c) { from.set(x, y, c); });
  step(from, to, rule);
  b.clear();
  to.forEach([&](int x, int y, int c) { b.set(x, y, c); });
}
