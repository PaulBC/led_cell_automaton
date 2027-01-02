// The board as text, in two forms. A color is 0xRRGGBB, and there are four, for cells 1 to 4.
#pragma once
#include <math.h>
#include <stdio.h>
#include <string>
#include "../ca/cells.h"

// A picture for a terminal window. Each character is two cells, one above the other.
// out is called with pieces of text.
template <class Out>
void drawText(const Cells& c, const uint8_t* colors, const uint32_t* palette, Out out) {
  static uint8_t g[MAX_H][MAX_W];
  memset(g, 0, sizeof g);
  for (int k = 0; k < c.n; k++) g[c.at[k] / W][c.at[k] % W] = colors ? colors[k] : 1;
  auto paint = [&](const char* start, int state) {
    char text[30];
    const uint32_t p = !state ? 0x281412 : palette[state - 1] == 0xff0000 ? 0xff4226 : palette[state - 1];
    snprintf(text, sizeof text, "%s%d;%d;%dm", start, int(p >> 16), int(p >> 8 & 255), int(p & 255));
    out(text);
  };
  out("\x1b[H");                                  // to the top left, without clearing
  for (int y = 0; y < H; y += 2) {
    int last = -1;
    for (int x = 0; x < W; x++) {
      const int both = g[y][x] << 4 | g[y + 1][x];
      if (both != last) { paint("\x1b[38;2;", both >> 4); paint("\x1b[48;2;", both & 15); last = both; }
      out("\xe2\x96\x80");                        // the upper half block
    }
    out("\x1b[0m\r\n");
  }
}

// One line for pc/view.py to read: LIGHT, and then for each dot a period if it's dark, or else
// its red, green and blue as two hex digits each, where 255 squared is as bright as a dot can be.
// That is the form pretend_panel.h writes. This one works it out from the brightness setting,
// with the curve that the panel library uses.
template <class Out>
void writeLine(const Cells& c, const uint8_t* colors, const uint32_t* palette, int brightness, Out out) {
  char lit[4][7];
  for (int i = 0; i < 4; i++) {
    int level[3];
    for (int k = 0; k < 3; k++) {
      const float l = (palette[i] >> (16 - 8 * k) & 255) / 2.55f, share = l <= 8 ? l / 902.3f : powf((l + 16) / 116, 3);
      level[k] = lroundf(255 * sqrtf(share * brightness / 255 * 56 / 64));
    }
    snprintf(lit[i], sizeof lit[i], "%02x%02x%02x", level[0], level[1], level[2]);
  }
  std::string line = "LIGHT ";
  line.reserve(line.size() + W * H + 5 * c.n + 1);
  int at = 0;
  for (int k = 0; k < c.n; k++) {
    line.append(c.at[k] - at, '.');
    line += lit[colors ? colors[k] - 1 : 0];
    at = c.at[k] + 1;
  }
  line.append(W * H - at, '.');
  line += '\n';
  out(line.c_str());
}
