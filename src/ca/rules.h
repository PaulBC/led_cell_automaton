// The kinds of rule, as tables. Nothing here knows how the board is kept: see grid.h and cell_list.h.
//
// A cell is dark (state 0) or one of four colors (1 to 4). With a two-state rule the colors
// change nothing about what lives: a new cell takes the color most of its parents have, and if
// that's a tie, the one color they lack. That makes B3/S23 into QuadLife.
#pragma once
#include <ctype.h>
#include <stdint.h>
#include <string.h>
#include <algorithm>
#include <memory>
#include <string>
#include <vector>

constexpr int STATES = 5;

// ---- Rules that look at a cell and its eight neighbors ----
//
// The table has one entry for each of the 512 ways the 3 by 3 square can look. The
// index holds the left column in bits 8 to 6, the middle column in 5 to 3 and the
// right column in 2 to 0, with the top cell of each column in its high bit. So the
// cell itself is bit 4. Entry 0 must be 0, or empty space would fill up.
struct Rule {
  bool live[512];
};

// For example "B3/S23". Any other table can be filled in by hand or by a loop.
inline Rule lifeLike(const char* text) {
  Rule r{};
  bool survive = false;
  for (; *text; text++) {
    if (*text == 'B' || *text == 'b') survive = false;
    if (*text == 'S' || *text == 's') survive = true;
    if (*text < '0' || *text > '8') continue;
    for (int i = 0; i < 512; i++)
      if (__builtin_popcount(i & ~16) == *text - '0' && bool(i & 16) == survive) r.live[i] = true;
  }
  r.live[0] = false;
  return r;
}

// ---- Rules that change 2 by 2 blocks ----
//
// The blocks start on even cells in even generations and on odd cells in odd ones.
// Bits of the index: 1 top left, 2 top right, 4 bottom left, 8 bottom right.
// Two tables, for even and odd generations, each with 0 at entry 0.
struct BlockRule {
  uint8_t to[2][16];
};

// Critters turns empty space on and off every generation. Here every other
// generation is inverted, so empty space stays empty and the list stays short.
inline BlockRule critters() {
  const uint8_t plain[16] = {15, 14, 13, 3, 11, 5, 6, 1, 7, 9, 10, 2, 12, 4, 8, 0};
  BlockRule r;
  for (int i = 0; i < 16; i++) {
    r.to[0][i] = 15 - plain[i];
    r.to[1][i] = plain[15 - i];
  }
  return r;
}

// ---- Rules with more than two states ----

// The square is given as the cell and then its neighbors: N NE E SE S SW W NW
struct StatesRule {
  virtual ~StatesRule() {}
  virtual int next(const uint8_t* n) = 0;
};

inline int tableIndex(const uint8_t* n, bool (*live)(int)) {
  static const uint8_t bit[9] = {4, 5, 2, 1, 0, 3, 6, 7, 8};      // see Rule
  int i = 0;
  for (int k = 0; k < 9; k++) i |= live(n[k]) << bit[k];
  return i;
}

// A two-state rule, with colors that are passed on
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
