// The board as text, in two forms. A color is 0xRRGGBB, and there are four, for cells 1 to 4.
#pragma once
#include <math.h>
#include <stdio.h>
#include <string>
#include "afterglow.h"

// A picture for a terminal window. Each character is two cells, one above the other.
// out is called with pieces of text.
template <class Out>
void drawText(const Board& b, const uint32_t* palette, Out out) {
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
      const int both = b.get(x, y) << 4 | b.get(x, y + 1);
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
void writeLine(const Board& b, const Afterglow& glow, const uint32_t* palette, int brightness, Out out) {
  // Each color takes a while to work out, and the same ones come up again and again, so keep some
  struct { uint32_t rgb = ~0u; char text[7]; } known[64];
  auto light = [&](uint32_t rgb) -> const char* {
    auto& k = known[((rgb >> 16) + (rgb >> 8) + rgb) % 64];
    if (k.rgb == rgb) return k.text;
    int level[3];
    for (int i = 0; i < 3; i++) {
      const float l = (rgb >> (16 - 8 * i) & 255) / 2.55f, share = l <= 8 ? l / 902.3f : powf((l + 16) / 116, 3);
      level[i] = lroundf(255 * sqrtf(share * brightness / 255 * 56 / 64));
    }
    k.rgb = rgb;
    snprintf(k.text, sizeof k.text, "%02x%02x%02x", level[0], level[1], level[2]);
    return k.text;
  };
  int lights = 0;
  glow.forEach(b, [&](int, int, int, int) { lights++; });
  std::string line = "LIGHT ";
  line.reserve(line.size() + W * H + 5 * lights + 1);
  int at = 0;
  glow.forEach(b, [&](int x, int y, int color, int level) {
    line.append(y * W + x - at, '.');
    line += light(dim(palette[color - 1], level));
    at = y * W + x + 1;
  });
  line.append(W * H - at, '.');
  line += '\n';
  out(line.c_str());
}
