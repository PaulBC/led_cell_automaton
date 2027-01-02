// Cells that fade out after they die, instead of going dark at once.
//
// A trail is so many generations long, and not so many seconds. So a glider's is the same length at any
// speed, and there are no extra pictures to draw.
#pragma once
#include <vector>
#include "../ca/board.h"

class Trails {
 public:
  // How many generations it takes to fade, up to 200. With 0 there are no trails, and this takes no memory.
  void length(int generations) {
    if (generations == steps) return;
    steps = generations;
    clear();
  }
  void clear() {
    age = std::vector<uint8_t>(steps ? W * H : 0, 255);
    color = std::vector<uint8_t>(age.size());
  }
  // The board has moved on by one generation
  void follow(const Board& b) {
    if (!steps) return;
    for (uint8_t& a : age) if (a < 255) a++;
    b.forEach([this](int x, int y, int c) { age[y * W + x] = 0; color[y * W + x] = c; });
  }
  // Call f(x, y, color, level) for each light that's on, along the rows from the top. A live cell's level
  // is 255. A dead one starts at half of that, so that it's easy to tell which are alive.
  template <class F>
  void forEach(const Board& b, F f) const {
    if (!steps) { b.forEach([&](int x, int y, int c) { f(x, y, c, 255); }); return; }
    for (int y = 0, i = 0; y < H; y++)
      for (int x = 0; x < W; x++, i++)
        if (age[i] <= steps) f(x, y, color[i], age[i] ? 128 * (steps + 1 - age[i]) / steps : 255);
  }

 private:
  int steps = 0;
  std::vector<uint8_t> age, color;                // generations since each cell was alive, and its color then
};

// A color, 0xRRGGBB, at a level up to 255
inline uint32_t dim(uint32_t rgb, int level) {
  return (rgb >> 16) * level / 255 << 16 | (rgb >> 8 & 255) * level / 255 << 8 | (rgb & 255) * level / 255;
}
