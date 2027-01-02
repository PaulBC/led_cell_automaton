// The display, as the rest of the program sees it: a board of W by H lights. Which panels it's made
// of, how they're wired, and whether there are any at all is known only in this folder.
//
//   begin(layout, order)             set the size of the board and start it, dark. Before anything else!
//   arrange(order)                   say which panel is where, if they aren't as the layout has them
//   has(layout)                      is there one with this name?
//   about()                          its size, and the layouts to choose from, as JSON for the web page
//   brightness(0 to 255)
//   FRAME                            ms between pictures while cells fade
//   show(board, glow, palette)       palette is 0xRRGGBB for each of the four colors
#pragma once
#include <Arduino.h>
#include "afterglow.h"
#include "panels.h"

namespace display {
static void print(const char* s) { Serial.print(s); }

inline std::string arrange(const std::string& order) {
  const std::string wrong = ::arrange(order);
#ifdef EMULATOR
  if (wrong.empty()) describePanels(print);
#endif
  return wrong;
}
inline void choose(const std::string& name, const std::string& order) {
  if (!useLayout(name)) Serial.printf("There is no layout called %s.\n", name.c_str());
  const std::string wrong = arrange(order);
  if (!wrong.empty()) Serial.println(wrong.c_str());
}
inline bool has(const std::string& name) {
  for (const Layout& l : LAYOUTS) if (name == l.name) return true;
  return false;
}
inline std::string about() {
  std::string s = "\"size\":\"" + std::to_string(W) + "x" + std::to_string(H) + "\",\"panels\":" + std::to_string(layout->count) + ",\"started\":\"" + layout->name + "\",\"layouts\":{";
  for (const Layout& l : LAYOUTS) s += std::string(&l == LAYOUTS ? "" : ",") + "\"" + l.name + "\":\"" + l.title + "\"";
  return s + "}";
}
}  // namespace display

#ifdef NO_PANEL                                   // write each picture to the console for pc/view.py
#include "text.h"

namespace display {
static int level = 0;
constexpr uint32_t FRAME = 80;                    // writing one takes the emulator a while

inline void begin(const std::string& name, const std::string& order) {
  Serial.updateBaudRate(2000000);
  choose(name, order);
}
inline void brightness(int b) { level = b; }
inline void show(const Board& b, const Afterglow& glow, const uint32_t* palette) { writeLine(b, glow, palette, level, print); }
}  // namespace display

#else                                             // real panels, or pretend ones on the same wires
#include "boards.h"
#ifdef EMULATOR
#include "pretend_panel.h"
#endif

namespace display {
#ifdef EMULATOR
constexpr uint32_t FRAME = 100;                   // the pretend panel takes a while over each one
#else
constexpr uint32_t FRAME = 30;
#endif

// The library sees all the panels as one long strip. This is null if it couldn't start.
static MatrixPanel_I2S_DMA* strip;

inline void begin(const std::string& name, const std::string& order) {
  choose(name, order);
  HUB75_I2S_CFG cfg(layout->across, layout->down, layout->count, boardPins);
  // As in Apollo's own firmware for the M-1, and for most others: plain shift registers, and the clock
  // the usual way up. If a panel stays dark or its colors are washed out, try
  // cfg.driver = HUB75_I2S_CFG::FM6126A.
  cfg.clkphase = false;
  cfg.double_buff = true;
  strip = new MatrixPanel_I2S_DMA(cfg);
  if (!strip->begin()) {
    Serial.println("The display didn't start. There may not be enough memory for this many panels.");
    strip = nullptr;                              // the web page still works, to choose another layout
    return;
  }
  strip->setBrightness8(0);
  strip->clearScreen();
#ifdef EMULATOR
  watchPretendPanel();
#endif
}
inline void brightness(int b) { if (strip) strip->setBrightness8(b); }
inline void show(const Board& b, const Afterglow& glow, const uint32_t* palette) {
  if (!strip) return;
  strip->clearScreen();
  glow.forEach(b, [palette](int x, int y, int color, int level) {
    const uint32_t p = dim(palette[color - 1], level);
    boardToStrip(x, y);
    strip->drawPixelRGB888(x, y, p >> 16, p >> 8, p);
  });
  strip->flipDMABuffer();
}
}  // namespace display
#endif
