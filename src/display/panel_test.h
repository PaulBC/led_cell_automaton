// A test picture, for putting the display together from several panels.
//
// Each place on the board has its number, in the order that the data cable should go through them, and
// an arrow pointing up. If the numbers aren't in order, or an arrow points down, then a panel isn't where
// the program thinks it is.
#pragma once
#include <stdlib.h>
#include "../shows/shows.h"
#include "panels.h"

class PanelTest : public Show {
 public:
  PanelTest() {
    static const char* const digits[] = {"010110010010010010111", "111001001111100100111", "111001001111001001111", "101101101111001001001"};
    std::vector<std::vector<uint8_t>> g(H, std::vector<uint8_t>(W));
    for (int i = 0; i < layout->count; i++) {
      const Panel& p = layout->places[i];
      const int left = p.x + wideOf(p) / 2 - 14, top = p.y + highOf(p) / 2 - 10, c = i % 4 + 1;
      for (int y = 0; y < 21; y++) for (int x = 0; x < 9; x++) if (digits[i % 4][y / 3 * 3 + x / 3] == '1') g[top + y][left + x] = c;
      for (int y = 0; y < 21; y++) for (int x = -7; x <= 7; x++) if (y < 8 ? abs(x) <= y : abs(x) <= 1) g[top + y][left + 20 + x] = c;
      for (int x = 0; x < wideOf(p); x++) g[p.y][p.x + x] = g[p.y + highOf(p) - 1][p.x + x] = c;
      for (int y = 0; y < highOf(p); y++) g[p.y + y][p.x] = g[p.y + y][p.x + wideOf(p) - 1] = c;
    }
    for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) if (g[y][x]) board.add(x, y, g[y][x]);
  }
  bool update(uint32_t, time_t) override { return !shown && (shown = true); }
  const Cells& cells() const override { return board.cells; }
  const uint8_t* colors() const override { return board.color.data(); }

 private:
  Board board;
  bool shown = false;
};
