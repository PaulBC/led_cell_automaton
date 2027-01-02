// The board as a plain grid, one byte for each cell: 0 if it's dark, or its color, 1 to 4. This is the usual
// way. cell_list.h has another, which does the same things, and board.h says which one is used.
#pragma once
#include "rules.h"

// The board is W by H, with its edges joined up. That's set once, before any board is made.
constexpr int MAX_W = 96, MAX_H = 64;               // both even, and MAX_W at most 250
inline int W = 64, H = 64;
inline void setBoard(int w, int h) { W = w; H = h; }

class Grid {
 public:
  void clear() { std::fill(cells.begin(), cells.end(), 0); }
  int get(int x, int y) const { return cells[y * W + x]; }
  void set(int x, int y, int color) { cells[y * W + x] = color; }
  const uint8_t* row(int y) const { return &cells[y * W]; }
  uint8_t* row(int y) { return &cells[y * W]; }

  int count() const { return cells.size() - std::count(cells.begin(), cells.end(), 0); }
  bool colored() const { return *std::max_element(cells.begin(), cells.end()) > 1; }     // is anything not color 1?
  bool operator==(const Grid& b) const { return cells == b.cells; }

  // Call f(x, y, color) for each live cell, along the rows from the top
  template <class F>
  void forEach(F f) const {
    for (int y = 0, i = 0; y < H; y++) for (int x = 0; x < W; x++, i++) if (cells[i]) f(x, y, cells[i]);
  }

 private:
  std::vector<uint8_t> cells = std::vector<uint8_t>(W * H);
};

// One generation, from a to b. For the first two, every live cell of a must be color 1.

// Slide a 3 by 3 window along each row, keeping it as an index into the table.
inline void step(const Grid& a, Grid& b, const Rule& rule) {
  for (int y = 0; y < H; y++) {
    const uint8_t *up = a.row((y + H - 1) % H), *mid = a.row(y), *low = a.row((y + 1) % H);
    uint8_t* to = b.row(y);
    auto column = [&](int x) { return up[x] << 2 | mid[x] << 1 | low[x]; };
    int window = column(W - 1) << 3 | column(0);
    for (int x = 0; x < W; x++) {
      window = (window << 3 | column(x + 1 < W ? x + 1 : 0)) & 511;
      to[x] = rule.live[window];
    }
  }
}

inline void step(const Grid& a, Grid& b, const BlockRule& rule, uint32_t generation) {
  const int odd = generation & 1;
  for (int y = odd; y < H + odd; y += 2)
    for (int x = odd; x < W + odd; x += 2) {
      const int right = (x + 1) % W, below = (y + 1) % H;          // x and y themselves are always on the board
      const int to = rule.to[odd][a.get(x, y) | a.get(right, y) << 1 | a.get(x, below) << 2 | a.get(right, below) << 3];
      b.set(x, y, to & 1);
      b.set(right, y, to >> 1 & 1);
      b.set(x, below, to >> 2 & 1);
      b.set(right, below, to >> 3 & 1);
    }
}

inline void step(const Grid& a, Grid& b, StatesRule& rule) {
  for (int y = 0; y < H; y++) {
    const uint8_t *u = a.row((y + H - 1) % H), *m = a.row(y), *d = a.row((y + 1) % H);
    uint8_t* to = b.row(y);
    for (int x = 0; x < W; x++) {
      const int l = (x + W - 1) % W, r = (x + 1) % W;
      const uint8_t n[9] = {m[x], u[x], u[r], m[r], d[r], d[x], d[l], m[l], u[l]};
      const bool empty = !(n[0] | n[1] | n[2] | n[3] | n[4] | n[5] | n[6] | n[7] | n[8]);
      to[x] = empty ? 0 : rule.next(n);
    }
  }
}
