// Cells that fade after they die, like the phosphor of an old screen, instead of going dark at once.
//
// It's as if a beam held each live cell at full brightness for the whole generation. When the beam goes, the
// light drops at once to a quarter, so a live cell is always plainly brighter than a dead one. From there
// it's exp(-t / tau), where tau is how long it takes to fall to 37 percent of that. So the fading goes by
// the clock on the wall and not by generations, and needs pictures in between them.
#pragma once
#include <math.h>
#include <stdint.h>
#include <vector>
#include "../ca/board.h"

class Afterglow {
 public:
  // tau in seconds, up to 5. With 0 there is no afterglow, and this takes no memory.
  void length(float seconds) {
    if (seconds == tau) return;
    tau = seconds;
    clear();
  }
  void clear() {
    color = std::vector<uint8_t>(tau > 0 ? W * H : 0);
    died = std::vector<uint16_t>(color.size());
    fading = false;
  }
  // Call this before each picture. ms is any steady count of milliseconds.
  void update(const Board& b, uint32_t ms) {
    if (color.empty()) return;
    now = ms / TICK;
    for (size_t i = 0; i < color.size(); i++)     // for now, as if they all died
      if (color[i] & LIVE) { color[i] &= ~LIVE; died[i] = now; }
    b.forEach([this](int x, int y, int c) { color[y * W + x] = c | LIVE; });
    fading = false;
    for (size_t i = 0; i < color.size(); i++) {
      if (!color[i] || color[i] & LIVE) continue;
      if (level(since(i)) > 0) fading = true;
      else color[i] = 0;
    }
  }
  bool isFading() const { return fading; }        // will another picture look different, even if no cell changes?

  // Call f(x, y, color, level) for each light that's on, along the rows from the top. The level is 255 for
  // a live cell.
  template <class F>
  void forEach(const Board& b, F f) const {
    if (color.empty()) { b.forEach([&](int x, int y, int c) { f(x, y, c, 255); }); return; }
    for (int y = 0, i = 0; y < H; y++)
      for (int x = 0; x < W; x++, i++)
        if (color[i]) f(x, y, color[i] & ~LIVE, color[i] & LIVE ? 255 : level(since(i)));
  }

  // What to multiply a color by, out of 255, so many seconds after the cell died. The panel takes colors as
  // the eye sees them, by the CIE's curve, where half the number is about a fifth of the light. So this
  // has to go back from light to that.
  int level(float seconds) const {
    const float light = START * expf(-seconds / tau);
    return std::max(0, int(lroundf(255 * (1.16f * cbrtf(light) - .16f))));
  }

 private:
  float since(size_t i) const { return uint16_t(now - died[i]) * TICK / 1000.f; }
  static constexpr float START = .25f;
  static constexpr uint8_t LIVE = 128;
  static constexpr int TICK = 10;                 // ms. It can count to 655 seconds, and nothing glows for that long.
  float tau = 0;
  bool fading = false;
  uint16_t now = 0;
  std::vector<uint8_t> color;                     // 1 to 4, and LIVE if it's alive, or 0 once it's dark
  std::vector<uint16_t> died;                     // when that was
};

// A color, 0xRRGGBB, at a level up to 255
inline uint32_t dim(uint32_t rgb, int level) {
  return (rgb >> 16) * level / 255 << 16 | (rgb >> 8 & 255) * level / 255 << 8 | (rgb & 255) * level / 255;
}
