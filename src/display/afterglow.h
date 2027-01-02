// Cells that fade after they die, like the phosphor of an old screen, instead of going dark at once.
//
// The light is exp(-t / tau), where t is the time since the cell was alive, and tau is how long it takes to
// fall to 37 percent. So it goes by the clock on the wall and not by generations, and needs pictures in
// between them.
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
    alive = std::vector<uint16_t>(color.size());
    fading = false;
  }
  // Call this before each picture. ms is any steady count of milliseconds.
  void update(const Board& b, uint32_t ms) {
    if (color.empty()) return;
    now = ms / TICK;
    b.forEach([this](int x, int y, int c) { color[y * W + x] = c; alive[y * W + x] = now; });
    fading = false;
    for (size_t i = 0; i < color.size(); i++) {
      if (!color[i] || alive[i] == now) continue;
      if (level(uint16_t(now - alive[i]) * TICK / 1000.f) > 0) fading = true;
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
        if (color[i]) f(x, y, color[i], level(uint16_t(now - alive[i]) * TICK / 1000.f));
  }

  // What to multiply a color by, out of 255, so many seconds after the cell died. The panel takes colors as
  // the eye sees them, by the CIE's curve, where half the number is about a fifth of the light. So this
  // has to go back from light to that.
  int level(float seconds) const {
    const float light = expf(-seconds / tau);
    return std::max(0, int(lroundf(255 * (1.16f * cbrtf(light) - .16f))));
  }

 private:
  static constexpr int TICK = 10;                 // ms. It can count to 655 seconds, and nothing glows for that long.
  float tau = 0;
  bool fading = false;
  uint16_t now = 0;
  std::vector<uint8_t> color;                     // what it was, or 0 once it's dark
  std::vector<uint16_t> alive;                    // when it last was
};

// A color, 0xRRGGBB, at a level up to 255
inline uint32_t dim(uint32_t rgb, int level) {
  return (rgb >> 16) * level / 255 << 16 | (rgb >> 8 & 255) * level / 255 << 8 | (rgb & 255) * level / 255;
}
