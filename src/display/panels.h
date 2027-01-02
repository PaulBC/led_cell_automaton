// How the display is put together from panels, and which light on which panel is each place on the board.
#pragma once
#include <stdio.h>
#include <string>
#include "../ca/cells.h"

// Where a panel goes: its top left corner on the board, and how many quarter turns clockwise it has been
// given, seen from the front.
struct Panel { int x, y, turn; };

constexpr int MAX_PANELS = 4;

// The arrangements to choose from. To add one, add a line. The board can't be bigger than MAX_W by MAX_H,
// in ca/cells.h, and the clock and the weave need patterns for its size.
//
// The places are in the order that the data cable goes through them. Turning every other panel brings
// the end of one next to the start of the next, so that short cables reach.
struct Layout {
  const char *name, *title;
  int w, h;                                       // the whole board
  int across, down, count;                        // each panel, before it's turned, and how many
  Panel places[MAX_PANELS];
};
static const Layout LAYOUTS[] = {
    {"one", "One panel, 64 by 64", 64, 64, 64, 64, 1, {{0, 0, 0}}},
    {"wall", "Two of 64 by 32, stacked: 64 by 64", 64, 64, 64, 32, 2, {{0, 0, 0}, {0, 32, 2}}},
    {"wide", "Three of 64 by 32, on end: 96 by 64", 96, 64, 64, 32, 3, {{0, 0, 1}, {32, 0, 3}, {64, 0, 1}}},
};

inline const Layout* layout = &LAYOUTS[0];
inline Panel panels[MAX_PANELS] = {{0, 0, 0}};    // where each one really is, in the order of the cable

// Say how somebody's panels differ from the layout. For each one in the order of the cable, it has the
// number of its place, and an r if it's the other way round: "1 2 3" is the layout as it is, and "2r 1 3"
// has the first two swapped, and the first of them upside down. Returns what is wrong, or nothing.
inline std::string arrange(const std::string& order) {
  Panel made[MAX_PANELS];
  int n = 0, used = 0;
  for (const char* p = order.c_str(); *p;) {
    if (*p == ' ') { p++; continue; }
    const int place = *p++ - '1';
    if (place < 0 || place >= layout->count || used >> place & 1 || n == layout->count) return "The order of the panels doesn't make sense.";
    used |= 1 << place;
    made[n] = layout->places[place];
    if (*p == 'r') { made[n].turn = (made[n].turn + 2) % 4; p++; }
    n++;
  }
  if (n && n != layout->count) return "The order of the panels leaves some out.";
  for (int i = 0; i < layout->count; i++) panels[i] = n ? made[i] : layout->places[i];
  return "";
}

// Choose a layout by name. This sets the size of the board, so it has to come before anything else.
inline bool useLayout(const std::string& name) {
  for (const Layout& l : LAYOUTS) {
    if (name != l.name) continue;
    layout = &l;
    setBoard(l.w, l.h);
    arrange("");
    return true;
  }
  return false;
}

// How wide and high a panel is, the way it's mounted
inline int wideOf(const Panel& p) { return p.turn % 2 ? layout->down : layout->across; }
inline int highOf(const Panel& p) { return p.turn % 2 ? layout->across : layout->down; }

// The panel library sees one long strip. What is sent first ends up in the last panel.
// This changes a place on the board to the place on the strip that lights it.
inline void boardToStrip(int& x, int& y) {
  const int across = layout->across, down = layout->down;
  for (int i = 0; i < layout->count; i++) {
    const Panel& p = panels[i];
    const int a = x - p.x, b = y - p.y;
    if (a < 0 || b < 0 || a >= wideOf(p) || b >= highOf(p)) continue;
    const int u = p.turn == 0 ? a : p.turn == 1 ? b : p.turn == 2 ? across - 1 - a : across - 1 - b;
    const int v = p.turn == 0 ? b : p.turn == 1 ? down - 1 - a : p.turn == 2 ? down - 1 - b : a;
    x = (layout->count - 1 - i) * across + u;
    y = v;
    return;
  }
}

// For pc/view.py: the board's size, and then each panel's place, size and turn
template <class Out>
void describePanels(Out out) {
  char text[40];
  snprintf(text, sizeof text, "PANELS %d %d", W, H);
  out(text);
  for (int i = 0; i < layout->count; i++) {
    const Panel& p = panels[i];
    snprintf(text, sizeof text, " %d,%d,%d,%d,%d", p.x, p.y, wideOf(p), highOf(p), p.turn);
    out(text);
  }
  out("\n");
}
