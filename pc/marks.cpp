// Makes src/clock/marks.h, after a change to the clocks in src/clock/pattern.h:
//   g++ -O2 -std=c++17 -o marks pc/marks.cpp && ./marks > /tmp/marks.h && mv /tmp/marks.h src/clock/marks.h
#include <stdio.h>
#include <string>
#include "../src/clock/clock.h"

static std::string rle(const Board& b) {
  std::string s;
  auto put = [&](int n, char what) { if (n > 1) s += std::to_string(n); if (n) s += what; };
  int x = 0, y = 0, run = 0;
  b.forEach([&](int cx, int cy, int) {
    if (run && cy == y && cx == x) { run++; x++; return; }
    put(run, 'o');
    if (cy > y) { put(cy - y, '$'); y = cy; x = 0; }
    put(cx - x, 'b');
    x = cx + 1;
    run = 1;
  });
  put(run, 'o');
  return s + "!";
}

static void marksFor(int w, int h) {
  setBoard(w, h);
  LifeClock clock;
  Board last, change;
  printf("\nstatic const char* const MARKS_%dx%d[%d] = {\n", w, h, DAY / MARK);
  for (int k = 0; k < DAY / MARK; k++) {
    for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) change.set(x, y, clock.board().get(x, y) != last.get(x, y));
    printf("  \"%s\",\n", rle(change).c_str());
    last = clock.board();
    for (int i = 0; i < MARK; i++) clock.tick();
  }
  printf("};\n");
}

int main() {
  printf("// Made by pc/marks.cpp. Where the clock is at every %d generations, for each size of board, so that it\n"
         "// can start from the latest one. Each is the cells that are different from the one before, in RLE.\n"
         "// There are few, because much of the clock goes round in step with ten minutes.\n"
         "#pragma once\n", MARK);
  for (const ClockPattern& c : CLOCKS) marksFor(c.w, c.h);
}
