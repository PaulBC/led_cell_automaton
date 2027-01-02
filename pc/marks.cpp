// Makes src/clock/marks.h, after a change to the clocks in src/clock/pattern.h:
//   g++ -O2 -std=c++17 -o marks pc/marks.cpp && ./marks > /tmp/marks.h && mv /tmp/marks.h src/clock/marks.h
#include <stdio.h>
#include <string>
#include "../src/clock/clock.h"

static std::string rle(const Cells& c) {
  std::string s;
  auto put = [&](int n, char what) { if (n > 1) s += std::to_string(n); if (n) s += what; };
  int x = 0, y = 0;
  for (int k = 0, run; k < c.n; k += run) {
    if (c.at[k] / W > y) { put(c.at[k] / W - y, '$'); y = c.at[k] / W; x = 0; }
    for (run = 1; k + run < c.n && c.at[k + run] == c.at[k] + run && c.at[k + run] / W == y; run++) {}
    put(c.at[k] % W - x, 'b');
    put(run, 'o');
    x = c.at[k] % W + run;
  }
  return s + "!";
}

static void marksFor(int w, int h) {
  setBoard(w, h);
  LifeClock clock;
  Cells last, change;
  printf("\nstatic const char* const MARKS_%dx%d[%d] = {\n", w, h, DAY / MARK);
  for (int k = 0; k < DAY / MARK; k++) {
    difference(clock.cells(), last, change);
    printf("  \"%s\",\n", rle(change).c_str());
    last = clock.cells();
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
