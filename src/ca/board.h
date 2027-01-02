// The board, and one step of any rule. Everything outside this folder uses Board, and can't tell which way
// it's kept. It's a grid unless the program is built with -DCELL_LIST.
#pragma once
#ifdef CELL_LIST
#include "cell_list.h"
using Board = CellList;
#else
#include "grid.h"
using Board = Grid;
#endif

struct AnyRule {
  enum Kind { TWO, BLOCKS, MANY } kind = TWO;
  Rule two;
  BlockRule blocks;
  std::unique_ptr<StatesRule> many;
  int states = 2;

  void step(const Board& a, Board& b, uint32_t generation) {
    if (kind == BLOCKS) ::step(a, b, blocks, generation);
    else if (kind == MANY) ::step(a, b, *many);
    else if (!a.colored()) ::step(a, b, two);
    else {
      InheritRule inherit;
      inherit.rule = two;
      ::step(a, b, inherit);
    }
  }
};

// Plain two-state RLE, from the top left corner
inline void readRLE(const char* text, Board& b) {
  int x = 0, y = 0, n = 0;
  b.clear();
  for (; *text && *text != '!'; text++) {
    if (*text >= '0' && *text <= '9') { n = n * 10 + *text - '0'; continue; }
    const int m = n ? n : 1;
    if (*text == 'b') x += m;
    else if (*text == 'o') for (int i = 0; i < m; i++) b.set(x++, y, 1);
    else if (*text == '$') { y += m; x = 0; }
    else continue;                                // a line break
    n = 0;
  }
}
