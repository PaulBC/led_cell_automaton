// How the display is put together from panels. Each one is listed in the order the data cable
// goes through them, starting with the one that the controller is plugged into.
//
// x and y are where its top left corner is on the board, and turn is how many quarter turns
// clockwise it has been given, seen from the front. Turning every other one brings the end of one
// next to the start of the next, so that short cables reach. If you mount yours another way,
// change this, and use the "panels" show to check it.
#pragma once
#include <stdio.h>
#include "../life/cells.h"

struct Panel { int x, y, turn; };

#if BOARD_W == 96                                 // three of 64 by 32, standing on end, side by side
constexpr int PANEL_ACROSS = 64, PANEL_DOWN = 32;
constexpr Panel PANELS[] = {{0, 0, 1}, {32, 0, 3}, {64, 0, 1}};
#elif defined(TWO_PANELS)                         // two of 64 by 32, one above the other
constexpr int PANEL_ACROSS = 64, PANEL_DOWN = 32;
constexpr Panel PANELS[] = {{0, 0, 0}, {0, 32, 2}};
#else                                             // one of 64 by 64
constexpr int PANEL_ACROSS = 64, PANEL_DOWN = 64;
constexpr Panel PANELS[] = {{0, 0, 0}};
#endif
constexpr int PANEL_COUNT = sizeof PANELS / sizeof PANELS[0];

// How wide and high a panel is, the way it's mounted
constexpr int wideOf(const Panel& p) { return p.turn % 2 ? PANEL_DOWN : PANEL_ACROSS; }
constexpr int highOf(const Panel& p) { return p.turn % 2 ? PANEL_ACROSS : PANEL_DOWN; }

// The panel library sees one long strip. What is sent first ends up in the last panel.
// This changes a place on the board to the place on the strip that lights it.
inline void boardToStrip(int& x, int& y) {
  for (int i = 0; i < PANEL_COUNT; i++) {
    const Panel& p = PANELS[i];
    const int a = x - p.x, b = y - p.y;
    if (a < 0 || b < 0 || a >= wideOf(p) || b >= highOf(p)) continue;
    const int across = p.turn == 0 ? a : p.turn == 1 ? b : p.turn == 2 ? PANEL_ACROSS - 1 - a : PANEL_ACROSS - 1 - b;
    const int down = p.turn == 0 ? b : p.turn == 1 ? PANEL_DOWN - 1 - a : p.turn == 2 ? PANEL_DOWN - 1 - b : a;
    x = (PANEL_COUNT - 1 - i) * PANEL_ACROSS + across;
    y = down;
    return;
  }
}

// For pc/view.py: the board's size, and then each panel's place, size and turn
template <class Out>
void describePanels(Out out) {
  char text[40];
  snprintf(text, sizeof text, "PANELS %d %d", W, H);
  out(text);
  for (const Panel& p : PANELS) {
    snprintf(text, sizeof text, " %d,%d,%d,%d,%d", p.x, p.y, wideOf(p), highOf(p), p.turn);
    out(text);
  }
  out("\n");
}
