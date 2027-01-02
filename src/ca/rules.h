// Every kind of rule this can run, and one step of any of them, in up to four colors.
//
// A cell is dark (state 0) or one of four colors (1 to 4). With a two-state rule the colors
// change nothing about what lives: a new cell takes the color most of its parents have, and if
// that's a tie, the one color they lack. That makes B3/S23 into QuadLife.
#pragma once
#include <ctype.h>
#include <memory>
#include <string>
#include <vector>
#include "cells.h"

constexpr int STATES = 5;

struct Board {
  Cells cells;
  std::vector<uint8_t> color = std::vector<uint8_t>(W * H);        // for each cell in the list, 1 to 4
  void clear() { cells.n = 0; }
  void add(int x, int y, int c) { color[cells.n] = c; cells.add(x, y); }
  bool operator==(const Board& b) const { return cells == b.cells && std::equal(color.begin(), color.begin() + cells.n, b.color.begin()); }
};

// ---- Rules with more than two states ----

// The square is given as the cell and then its neighbors: N NE E SE S SW W NW
struct StatesRule {
  virtual ~StatesRule() {}
  virtual int next(const uint8_t* n) = 0;
};

inline int tableIndex(const uint8_t* n, bool (*live)(int)) {
  static const uint8_t bit[9] = {4, 5, 2, 1, 0, 3, 6, 7, 8};      // see Rule in cells.h
  int i = 0;
  for (int k = 0; k < 9; k++) i |= live(n[k]) << bit[k];
  return i;
}

struct InheritRule : StatesRule {
  Rule rule;
  int next(const uint8_t* n) override {
    if (!rule.live[tableIndex(n, [](int s) { return s > 0; })]) return 0;
    if (n[0]) return n[0];
    int count[STATES] = {}, most = 0, winner = 0, tied = 0, kinds = 0, lacking = 0;
    for (int k = 1; k < 9; k++) count[n[k]]++;
    for (int c = 1; c < STATES; c++) {
      if (count[c]) kinds++; else lacking = c;
      if (count[c] > most) { most = count[c]; winner = c; tied = 1; }
      else if (count[c] == most) tied++;
    }
    return tied > 1 && kinds == STATES - 2 ? lacking : winner;
  }
};

struct GenerationsRule : StatesRule {
  Rule rule;
  int states;
  int next(const uint8_t* n) override {
    if (n[0] > 1) return (n[0] + 1) % states;
    if (rule.live[tableIndex(n, [](int s) { return s == 1; })]) return 1;
    return n[0] && states > 2 ? 2 : 0;
  }
};

struct TreeRule : StatesRule {
  int states = 0, neighbors = 0;
  std::vector<uint16_t> child;                    // `states` of them for each node. The last node is the root.
  int next(const uint8_t* n) override {
    static const uint8_t eight[] = {8, 2, 6, 4, 1, 7, 3, 5, 0}, four[] = {1, 7, 3, 5, 0};
    int at = child.size() / states - 1;
    for (int k = 0; k <= neighbors; k++) at = child[at * states + n[neighbors == 8 ? eight[k] : four[k]]];
    return at;
  }
};

struct TableRule : StatesRule {
  struct Line { uint8_t may[10]; int8_t same[10]; };   // the states allowed, and which must be equal
  int neighbors = 8;
  bool anyOrder = false;
  std::vector<Line> lines;
  std::vector<std::vector<uint8_t>> turns;        // the ways the symmetry can rearrange the neighbors
  std::vector<uint32_t> memory = std::vector<uint32_t>(4096, 0);   // recent answers

  int next(const uint8_t* n) override {
    uint8_t in[9] = {n[0]};
    for (int k = 1; k <= neighbors; k++) in[k] = n[neighbors == 8 ? k : 2 * k - 1];
    if (anyOrder) std::sort(in + 1, in + 1 + neighbors);
    uint32_t key = 1;
    for (int k = 0; k <= neighbors; k++) key = key * STATES + in[k];
    uint32_t& slot = memory[(key * 2654435761u) >> 20];
    if (slot >> 3 != key) slot = key << 3 | find(in);
    return slot & 7;
  }

 private:
  int find(const uint8_t* in) const {
    for (const Line& l : lines) {
      if (!(l.may[0] >> in[0] & 1)) continue;
      int8_t bound[10];
      if (anyOrder) {
        memset(bound, -1, sizeof bound);
        if (l.same[0] >= 0) bound[l.same[0]] = in[0];
        if (arrange(l, in, bound, 1, 0)) return output(l, bound);
        continue;
      }
      for (const auto& turn : turns) {
        memset(bound, -1, sizeof bound);
        int k = 0;
        for (; k <= neighbors; k++) if (!fits(l, k, in[turn[k]], bound)) break;
        if (k > neighbors) return output(l, bound);
      }
    }
    return in[0];                                 // a square that isn't listed stays as it is
  }
  static bool fits(const Line& l, int k, int state, int8_t* bound) {
    if (!(l.may[k] >> state & 1)) return false;
    if (l.same[k] < 0) return true;
    int8_t& b = bound[l.same[k]];
    if (b < 0) b = state;
    return b == state;
  }
  // Is there some order of the neighbors that fits? They are sorted, so equal ones are only tried once.
  bool arrange(const Line& l, const uint8_t* in, int8_t* bound, int k, int used) const {
    if (k > neighbors) return true;
    int last = -1;
    for (int i = 1; i <= neighbors; i++) {
      if (used >> i & 1 || in[i] == last) continue;
      last = in[i];
      int8_t trial[10];
      memcpy(trial, bound, sizeof trial);
      if (fits(l, k, in[i], trial) && arrange(l, in, trial, k + 1, used | 1 << i)) { memcpy(bound, trial, sizeof trial); return true; }
    }
    return false;
  }
  int output(const Line& l, const int8_t* bound) const {
    if (l.same[9] >= 0) return bound[l.same[9]];
    return __builtin_ctz(l.may[9]);
  }
};

// ---- Any rule ----

struct AnyRule {
  enum Kind { TWO, BLOCKS, MANY } kind = TWO;
  Rule two;
  BlockRule blocks;
  std::unique_ptr<StatesRule> many;
  int states = 2;

  void step(const Board& a, Board& b, uint32_t generation) {
    bool plain = true;
    for (int k = 0; k < a.cells.n; k++) plain &= a.color[k] == 1;
    if (kind == BLOCKS || (kind == TWO && plain)) {
      if (kind == TWO) ::step(a.cells, b.cells, two);
      else ::step(a.cells, b.cells, blocks, generation);
      std::fill_n(b.color.begin(), b.cells.n, 1);
      return;
    }
    using Row = uint8_t[MAX_W + 2];
    static std::vector<uint8_t> room;             // kept from one step to the next, but not made until it's needed
    room.assign((H + 2) * sizeof(Row), 0);
    Row* g = reinterpret_cast<Row*>(room.data());        // with a copy of each edge past the opposite one
    for (int k = 0; k < a.cells.n; k++) g[a.cells.at[k] / W + 1][a.cells.at[k] % W + 1] = a.color[k];
    memcpy(g[0], g[H], W + 2);
    memcpy(g[H + 1], g[1], W + 2);
    for (int y = 0; y < H + 2; y++) { g[y][0] = g[y][W]; g[y][W + 1] = g[y][1]; }
    InheritRule inherit;
    if (kind == TWO) inherit.rule = two;
    StatesRule& rule = kind == TWO ? inherit : *many;
    b.clear();
    for (int y = 1; y <= H; y++) {
      const uint8_t *u = g[y - 1], *m = g[y], *d = g[y + 1];
      for (int x = 1; x <= W; x++) {
        const uint8_t n[9] = {m[x], u[x], u[x + 1], m[x + 1], d[x + 1], d[x], d[x - 1], m[x - 1], u[x - 1]};
        if (!(n[0] | n[1] | n[2] | n[3] | n[4] | n[5] | n[6] | n[7] | n[8])) continue;
        if (const int c = rule.next(n)) b.add(x - 1, y - 1, c);
      }
    }
  }
};
