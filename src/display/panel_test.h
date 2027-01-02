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
    for (int i = 0; i < layout->count; i++) {
      const Panel& p = layout->places[i];
      const int left = p.x + wideOf(p) / 2 - 14, top = p.y + highOf(p) / 2 - 10, c = i % 4 + 1;
      for (int y = 0; y < 21; y++) for (int x = 0; x < 9; x++) if (digits[i % 4][y / 3 * 3 + x / 3] == '1') picture.set(left + x, top + y, c);
      for (int y = 0; y < 21; y++) for (int x = -7; x <= 7; x++) if (y < 8 ? abs(x) <= y : abs(x) <= 1) picture.set(left + 20 + x, top + y, c);
      for (int x = 0; x < wideOf(p); x++) for (int y : {0, highOf(p) - 1}) picture.set(p.x + x, p.y + y, c);
      for (int y = 0; y < highOf(p); y++) for (int x : {0, wideOf(p) - 1}) picture.set(p.x + x, p.y + y, c);
    }
  }
  bool update(uint32_t, time_t) override { return !shown && (shown = true); }
  const Board& board() const override { return picture; }

 private:
  Board picture;
  bool shown = false;
};
