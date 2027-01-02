// Checks on a PC.   g++ -O2 -std=c++17 -o test pc/test.cpp && ./test
// Add -DCELL_LIST to run the shows with the board as a list. Both ways of keeping it are always compared.
#include <stdio.h>
#include <chrono>
#include <random>
#include "../src/display/panels.h"
#include "../src/ca/cell_list.h"
#include "../src/display/afterglow.h"
#include "../src/shows/shows.h"

static int failed = 0;
static void check(const char* what, bool ok) { printf("%s  %s\n", ok ? "ok  " : "FAIL", what); failed += !ok; }

// Each way of keeping the board, against the plainest way of doing it, on random boards, edges included
using Plain = int[MAX_H][MAX_W];
template <class B>
static void testBoard(const char* name) {
  static Plain g, h;
  B a, b;
  std::mt19937 random(1);
  auto right = [&](const B& b, const Plain& g) {
    int live = 0;
    for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) { live += g[y][x] > 0; if (b.get(x, y) != g[y][x]) return false; }
    int last = -1, seen = 0;
    bool inOrder = true;
    b.forEach([&](int x, int y, int c) { inOrder &= y * W + x > last && c == g[y][x]; last = y * W + x; seen++; });
    return inOrder && seen == live && b.count() == live;
  };
  auto soup = [&](int percent, int colors) {
    a.clear();
    for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) a.set(x, y, g[y][x] = int(random() % 100) < percent ? 1 + random() % colors : 0);
  };
  auto around = [&](int x, int y) -> int& { return g[(y + H) % H][(x + W) % W]; };
  auto result = [&](const char* what, bool ok) { check((std::string(name) + ": " + what).c_str(), ok); };

  bool same = true;
  for (int trial = 0; trial < 3000; trial++) {
    Rule r = lifeLike(trial % 3 ? "B3/S23" : "B36/S23");
    if (trial % 3 == 2) for (int i = 1; i < 512; i++) r.live[i] = random() & 1;
    soup(trial % 101, 1);
    for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) {
      int i = 0;
      for (int dx = -1; dx <= 1; dx++) for (int dy = -1; dy <= 1; dy++) i = i << 1 | around(x + dx, y + dy);
      h[y][x] = r.live[i];
    }
    step(a, b, r);
    same &= right(a, g) && right(b, h);
  }
  result("3,000 boards and 1,000 random tables", same);

  // Critters, with its background flashing, against the inverted one
  const uint8_t plain[16] = {15, 14, 13, 3, 11, 5, 6, 1, 7, 9, 10, 2, 12, 4, 8, 0};
  const BlockRule blocks = critters();
  same = true;
  for (int trial = 0; trial < 50; trial++) {
    soup(trial * 2, 1);
    for (int t = 0; t < 40; t++) {
      for (int y = t & 1; y < H + (t & 1); y += 2) for (int x = t & 1; x < W + (t & 1); x += 2) {
        int* q[4] = {&around(x, y), &around(x + 1, y), &around(x, y + 1), &around(x + 1, y + 1)};
        int i = 0;
        for (int k = 0; k < 4; k++) i |= *q[k] << k;
        for (int k = 0; k < 4; k++) *q[k] = plain[i] >> k & 1;
      }
      for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) h[y][x] = g[y][x] ^ !(t & 1);
      step(a, b, blocks, t);
      std::swap(a, b);
      same &= right(a, h);
    }
  }
  result("Critters", same);

  // Any function at all of nine cells in five states
  struct Scramble : StatesRule {
    int next(const uint8_t* n) override { uint32_t v = 0; for (int k = 0; k < 9; k++) v = (v ^ n[k]) * 16777619u + k; return (v >> 13) % STATES; }
  } scramble;
  same = true;
  for (int trial = 0; trial < 100; trial++) {
    soup(trial, STATES - 1);
    same &= right(a, g);
    for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) {
      const uint8_t n[9] = {uint8_t(around(x, y)), uint8_t(around(x, y - 1)), uint8_t(around(x + 1, y - 1)), uint8_t(around(x + 1, y)), uint8_t(around(x + 1, y + 1)),
                            uint8_t(around(x, y + 1)), uint8_t(around(x - 1, y + 1)), uint8_t(around(x - 1, y)), uint8_t(around(x - 1, y - 1))};
      h[y][x] = std::count(n, n + 9, 0) == 9 ? 0 : scramble.next(n);
    }
    step(a, b, scramble);
    same &= right(b, h);
  }
  result("random rules with five states", same);

  soup(30, STATES - 1);
  same = true;
  for (int i = 0; i < 200000; i++) {
    const int x = random() % W, y = random() % H, c = random() % STATES;
    a.set(x, y, g[y][x] = c);
    if (i % 1000 == 0) same &= right(a, g);
  }
  result("200,000 random dots", same && right(a, g));
}

// A cell that dies, and one that doesn't
static void testAfterglow() {
  Board b;
  Afterglow glow;
  const float tau = .3f;
  glow.length(tau);
  b.set(3, 5, 2);
  b.set(W - 1, H - 1, 1);
  const uint32_t start = 655000;                  // soon before its count of time starts again
  glow.update(b, start);
  glow.update(b, start + 30000);                  // it lives for a long time, with no pictures in between
  bool right = !glow.isFading();
  b.set(3, 5, 0);
  int gone = 0;
  for (int t = 0; t < 5000; t += 10) {
    glow.update(b, start + 60000 + t);
    int seen = 0, level = 0;
    glow.forEach(b, [&](int x, int y, int color, int l) {
      seen++;
      if (x == 3) { level = l; right &= y == 5 && color == 2; } else right &= x == W - 1 && y == H - 1 && color == 1 && l == 255;
    });
    // the light that the panel library gives for that number
    const float l = level / 2.55f, light = l <= 8 ? l / 902.3f : powf((l + 16) / 116, 3);
    if (!gone) right &= fabsf(light - .25f * expf(-t / 1000.f / tau)) < .005f;
    if (!level && !gone) gone = t;
    right &= glow.isFading() == (level > 0) && seen == (level > 0 ? 2 : 1);
  }
  check("a cell is bright until it dies, and then a quarter as bright, and fades", right && gone > 800 && gone < 1600);
  glow.length(0);
  glow.update(b, 0);
  int lit = 0;
  glow.forEach(b, [&](int, int, int, int level) { lit += level == 255; });
  check("with no afterglow, only live cells are lit", lit == 1);
}

static void testLayout(const Layout& l) {
  printf("\n%s\n", l.title);
  useLayout(l.name);
  testBoard<Grid>("grid");
  testBoard<CellList>("cell list");
  testAfterglow();

  // The clock
  LifeClock clock;
  const Board first = clock.board();
  const auto begin = std::chrono::steady_clock::now();
  int early = 0, most = 0;
  bool marks = true;
  LifeClock other;
  for (int t = 1; t <= DAY; t++) {
    if (clock.generation % MARK == 0) {
      other.restart();
      other.skip((clockPattern().start + clock.generation) % DAY);
      marks &= other.board() == clock.board() && other.generation == clock.generation;
    }
    clock.tick();
    most = std::max(most, clock.board().count());
    if (t < DAY && clock.board() == first) early++;
  }
  const double us = std::chrono::duration<double, std::micro>(std::chrono::steady_clock::now() - begin).count() / DAY;
  check("the clock is back where it started after exactly one day", clock.board() == first && !early && clock.generation == 0);
  check("the 144 marks are all where the clock really is then", marks);
  printf("      at most %d live cells, %.1f microseconds a generation on this computer\n", most, us);

  // Keeping time
  auto at = [](int h, int m, int s) { return h * 3600 + m * 60 + s; };
  auto run = [&](int when) { int n = clock.behind(when); for (int i = 0; i < n; i++) clock.tick(); return n; };
  clock.restart();
  if (W == 64) check("generation 0 is 11:50:06 AM", clock.behind(at(11, 50, 6)) == 0);
  if (W == 96) check("generation 0 is 11:57:11 AM", clock.behind(at(11, 57, 11)) == 0);
  check("starting a minute too early, it runs nearly a day and doesn't wait", clock.behind(clockPattern().start - 66, true) == DAY - 66);
  check("4:48:36 PM is the right generation", run(at(16, 48, 36)) == (W == 64 ? 17910 : 17485));
  check("a second later it runs one generation", run(at(16, 48, 37)) == 1);
  check("five seconds ahead, it waits", clock.behind(at(16, 48, 32)) == 0);
  check("and goes on when the time catches up", clock.behind(at(16, 48, 37)) == 0 && clock.behind(at(16, 48, 38)) == 1);
  check("midnight is not special", run(at(23, 59, 59)) > 0 && run(0) == 1);
  run(at(1, 59, 59));
  check("clocks go forward: 1:59:59 to 3:00:00", run(at(3, 0, 0)) == 3601);
  run(at(1, 59, 59));
  check("clocks go back: 1:59:59 to 1:00:00", run(at(1, 0, 0)) == DAY - 3599);

  // The shows
  const BlockRule blocks = critters();
  Board start, a, b;
  readRLE(W == 96 ? WEAVE_96x64 : WEAVE_64x64, start);
  a = start;
  uint32_t period = 0;
  for (uint32_t t = 0; !period && t < 2000000; t++) {
    step(a, b, blocks, t);
    std::swap(a, b);
    if (t % 2 && a == start) period = t + 1;
  }
  check("the Critters weave repeats after 1,768,304 generations", period == 1768304);
  auto number = []() -> uint32_t { static std::mt19937 r(5); return r(); };
  std::string wrong;
  Show* life = makeShow("B3/S23", "", "", number, 1000, wrong);
  int pictures = 0, starts = 0, before = 0;
  for (uint32_t ms = 0; ms < 600000; ms++) if (life->update(ms, 0)) {
    const int n = life->board().count();
    pictures++;
    if (n > 1000 && before < 500) starts++;       // a fresh soup is about 1,200 cells, and ash is far fewer
    before = n;
  }
  Show* square = makeShow("square", "", "", number, 0, wrong);
  check("the Critters square starts with about half of 16 by 16", square->board().count() > 90 && square->board().count() < 166);
  check("a soup runs at its speed without knowing the time", pictures > 599000);
  check("and starts over when it has settled", starts > 20);
  check("a name that isn't a show is refused", !makeShow("penrose", "", "", number, 0, wrong) && !wrong.empty());
  for (const char* pattern : {"", "random", "bo$2bo$3o!"}) check("no rule means Life", makeShow("custom", "", pattern, number, 0, wrong) != nullptr);

  // The panels it's made of: every place on the board has its own light, however they're arranged
  auto covered = [&] {
    static bool used[MAX_H][MAX_PANELS * 64];
    memset(used, 0, sizeof used);
    for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) {
      int a = x, b = y;
      boardToStrip(a, b);
      if (a < 0 || b < 0 || a >= l.across * l.count || b >= l.down || used[b][a]) return false;
      used[b][a] = true;
    }
    return W * H == l.count * l.across * l.down;
  };
  check("the panels cover the board, once each", covered());
  check("the same with the first one the other way round", arrange(l.count == 1 ? "1r" : l.count == 2 ? "1r 2" : "1r 2 3").empty() && covered() && panels[0].turn == (l.places[0].turn + 2) % 4);
  check("and in the opposite order", arrange(l.count == 1 ? "1" : l.count == 2 ? "2 1" : "3 2 1").empty() && covered() && panels[0].x == l.places[l.count - 1].x);
  for (const char* bad : {"0", "1 1", "9", "1 2 3 4", "x"}) check((std::string("refused as an order: ") + bad).c_str(), !arrange(bad).empty());
  check("a blank order is the layout's own", arrange("").empty() && panels[0].turn == l.places[0].turn);

  // Rules and patterns from text
  Board p, q;
  AnyRule rule;
  auto cells = [&](const char* rle) { return readPattern(rle, rule, p).empty(); };
  auto ends = [&](const char* rle, int generations) {       // does p turn into this?
    Board want;
    for (int t = 0; t < generations; t++) { rule.step(p, q, t); std::swap(p, q); }
    return readPattern(rle, rule, want).empty() && p == want;
  };
  check("B3/S2-i34q is not Life", readRule("B3/S2-i34q", rule).empty() && rule.two.live[7 << 3 | 0] != lifeLike("B3/S23").live[7 << 3 | 0]);
  check("B3/S23 written other ways is the same", readRule(" b3s23 ", rule).empty() && !memcmp(rule.two.live, lifeLike("B3/S23").live, 512) &&
        readRule("23/3", rule).empty() && !memcmp(rule.two.live, lifeLike("B3/S23").live, 512) && readRule("B3/S23:T" + std::to_string(W) + "," + std::to_string(H), rule).empty());
  check("a blinker of two colors: each end takes the color most of its parents have", cells("x = 3, y = 3\n$ABA!") && ends("x = 3, y = 3\n.A$.B$.A!", 1));
  check("three parents of different colors make the fourth", cells("x = 3, y = 3\n$ABC!") && ends("x = 3, y = 3\n.D$.B$.D!", 1));
  check("Brian's Brain: a cell dies in two steps", readRule("B2/S/C3", rule).empty() && cells("A!") && ends("B!", 1));
  const std::string wires = "@RULE W\n@TABLE\nn_states:4\nneighborhood:Moore\nsymmetries:permute\nvar a={0,1,2,3}\nvar b=a\n";
  check("a broken .rule file is refused", !readRule(wires, rule).empty());
  for (const char* bad : {"", "hello", "B3/S29", "B3/S2-", "B03/S23", "M1,2,3", "MAPabc", "B2/S/C9", "B3/S23:P10,10", "@TREE\nnum_states=2\n", "@TABLE\nn_states:9\n"})
    check((std::string("refused: ") + std::string(bad).substr(0, 20)).c_str(), !readRule(bad, rule).empty());
  readRule("B3/S23", rule);
  for (const char* bad : {"", "97o!", "64$o!", "3?o!", "E!"}) check((std::string("refused as a pattern: ") + bad).c_str(), !readPattern(bad, rule, p).empty());

  // Drawing, and saving what was drawn
  {
    AutomatonShow show(number);
    wrong = show.load("B3/S23", "random 4", 0);
    for (int i = 0; i < 20000; i++) show.draw(number() % (W * H), number() % STATES);
    AnyRule life;
    readRule(show.ruleText(), life);
    check("a saved board comes back the same", readPattern(writePattern(show.board(), "B3/S23"), life, p).empty() && p == show.board());
    for (int i = 0; i < W * H; i++) show.draw(i, 1);
    for (int i : {-1, W * H, 99999}) show.draw(i, 1);
    check("it can be filled, and then cleared", show.board().count() == W * H && (show.clear(), !show.board().count()));
  }
}

int main() {
  for (const Layout& l : LAYOUTS) testLayout(l);
  printf("\n%s\n", failed ? "Something is wrong." : "All good.");
  return failed != 0;
}
