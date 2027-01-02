// The display, as the rest of the program sees it: a board of W by H lights. Which panels it's made
// of, how they're wired, and whether there are any at all is known only in this folder.
//
//   begin()                          start it, dark
//   brightness(0 to 255)
//   show(cells, colors, palette)     colors is 1 to 4 for each cell, or null if they're all 1, and
//                                    palette is 0xRRGGBB for each of the four
#pragma once
#include <Arduino.h>
#include "../life/cells.h"
#include "panels.h"

#ifdef NO_PANEL                                   // write each picture to the console for pc/view.py
#include "text.h"

namespace display {
static int level = 0;
static void print(const char* s) { Serial.print(s); }

inline void begin() {
  Serial.updateBaudRate(2000000);
  describePanels(print);
}
inline void brightness(int b) { level = b; }
inline void show(const Cells& c, const uint8_t* colors, const uint32_t* palette) { writeLine(c, colors, palette, level, print); }
}  // namespace display

#else                                             // real panels, or pretend ones on the same wires
#include "boards.h"
#ifdef EMULATOR
#include "pretend_panel.h"
#endif

namespace display {
static MatrixPanel_I2S_DMA* strip;                // the library sees all the panels as one long strip

inline void begin() {
  HUB75_I2S_CFG cfg(PANEL_ACROSS, PANEL_DOWN, PANEL_COUNT, boardPins);
  // As in Apollo's own firmware for the M-1, and for most others: plain shift registers, and the clock
  // the usual way up. If a panel stays dark or its colors are washed out, try
  // cfg.driver = HUB75_I2S_CFG::FM6126A.
  cfg.clkphase = false;
  cfg.double_buff = true;
  strip = new MatrixPanel_I2S_DMA(cfg);
  if (!strip->begin()) Serial.println("The panel didn't start. Is there enough memory?");
  strip->setBrightness8(0);
  strip->clearScreen();
#ifdef EMULATOR
  watchPretendPanel();
  describePanels([](const char* s) { Serial.print(s); });
#endif
}
inline void brightness(int b) { strip->setBrightness8(b); }
inline void show(const Cells& c, const uint8_t* colors, const uint32_t* palette) {
  strip->clearScreen();
  for (int k = 0; k < c.n; k++) {
    const uint32_t p = palette[colors ? colors[k] - 1 : 0];
    int x = c.at[k] % W, y = c.at[k] / W;
    boardToStrip(x, y);
    strip->drawPixelRGB888(x, y, p >> 16, p >> 8, p);
  }
  strip->flipDMABuffer();
}
}  // namespace display
#endif
