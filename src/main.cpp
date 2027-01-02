// Cellular automata on an LED panel, or a few of them together. This is the program for the chip. It
// keeps the time, over Wi-Fi, and passes things between the parts:
//
//   options.h     what has been chosen, kept in flash memory
//   web/          the web page where it's chosen
//   shows/        what can be shown, which is made from clock/ and ca/
//   display/      the lights
#include <Arduino.h>
#include <WiFi.h>
#include <time.h>
#include "display/display.h"
#include "display/panel_test.h"
#include "options.h"
#include "shows/shows.h"
#include "web/web.h"

static uint32_t palette[4];                       // 0xRRGGBB for cells in states 1 to 4

SET_LOOP_TASK_STACK_SIZE(16 * 1024);             // reading a rule from the web page goes deep

static std::string started;                       // the layout it started with. Another one needs a restart.
static Show* show;
static Afterglow glow;
static Web web;
static bool redraw = false;                       // the picture is the same, but not how it should look
static uint32_t picture = 0;                      // how many pictures there have been
static std::string running;                       // which show this is, so as not to start the same one again
static bool wasClock = false;                     // somebody drew on the clock, so now it's ordinary Life

// Do what the options say. fresh means start the show again even if it's the same one, unless it's
// the clock. Returns what is wrong with the options, or nothing.
static std::string useOptions(bool fresh) {
  for (const char* name : {"day", "night"}) if (number(name) < 0 || number(name) > 255) return "Brightness goes from 0 to 255.";
  for (const char* name : {"nightstarts", "nightends"}) if (number(name) < 0 || number(name) > 23) return "The night's hours go from 0 to 23.";
  const float speed = atof(option("speed").c_str());
  if (!(speed >= 0 && speed <= 60)) return "The speed goes from 0 to 60.";
  const float tau = atof(option("glow").c_str());
  if (!(tau == 0 || (tau >= 0.02f && tau <= 5))) return "The afterglow goes from 0.02 to 5 seconds, or 0 for none.";
  if (option("zone").empty()) return "There is no time zone.";
  if (option("layout") != started) return display::has(option("layout")) ? "" : "There is no such layout.";    // loop() will restart it
  uint32_t colors[4];
  for (int i = 0; i < 4; i++) {
    const std::string& c = option(i == 0 ? "color1" : i == 1 ? "color2" : i == 2 ? "color3" : "color4");
    if (c.size() != 7 || c[0] != '#' || c.find_first_not_of("0123456789abcdefABCDEF", 1) != std::string::npos) return "A color is # and then six hex digits.";
    colors[i] = strtoul(c.c_str() + 1, nullptr, 16);
  }

  static std::string order;                       // the one in use. Blank is the layout's own.
  if (option("order") != order) {
    const std::string wrong = display::arrange(option("order"));
    if (!wrong.empty()) return wrong;
    order = option("order");
  }
  std::string wanted = option("show") + "\n";
  if (option("show") == "custom") wanted += option("rule") + "\n" + option("pattern");
  if (!show || wanted != running || (fresh && show->automaton())) {
    // There may not be room for two. But the clock is small, and slow to start again.
    if (show && show->automaton()) { delete show; show = nullptr; running.clear(); }
    std::string wrong;
    Show* next = option("show") == "panels" ? new PanelTest : makeShow(option("show"), option("rule"), option("pattern"), [] { return esp_random(); }, speed, wrong);
    if (!next) return wrong;
    delete show;
    show = next;
    running = wanted;
    wasClock = redraw = false;
  } else redraw = true;
  if (!wasClock) show->speed(speed);
  glow.length(tau);
  memcpy(palette, colors, sizeof palette);
  setenv("TZ", option("zone").c_str(), 1);
  tzset();
  return "";
}

// Something to draw on. The clock turns into ordinary Life, at the same slow pace.
static AutomatonShow* edit() {
  if (show->automaton()) return show->automaton();
  if (option("show") != "clock" || !show->board().count()) return nullptr;
  auto* life = new AutomatonShow([] { return esp_random(); });
  life->load("B3/S23", writePattern(show->board(), ""), 1);
  delete show;
  show = life;
  wasClock = true;
  return life;
}

static void saveBoard() {
  AutomatonShow* a = show->automaton();
  a->makeEven();
  option("rule") = a->ruleText();
  option("pattern") = writePattern(a->board(), "");
  option("show") = "custom";
  if (wasClock) option("speed") = "1";
  for (Option& o : options) saveOption(o);
  running = option("show") + "\n" + option("rule") + "\n" + option("pattern");
  wasClock = false;
}

void setup() {
  Serial.begin(115200);
  loadOptions();
  display::begin(option("layout"), option("order"));
  started = option("layout");
  const std::string wrong = useOptions(true);
  if (!wrong.empty()) {
    Serial.printf("%s So this is the clock.\n", wrong.c_str());
    for (Option& o : options) if (!strcmp(o.name, "show")) o.value = "clock";
    useOptions(true);
  }
  if (!show) show = new ClockShow;
  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  WiFi.begin(WIFI_NAME, WIFI_PASSWORD);
  // this also asks again every hour or so, and keeps the chip's own clock right
  configTzTime(option("zone").c_str(), "pool.ntp.org", "time.google.com");
  web.begin({display::about, useOptions, [] { return show; }, edit, saveBoard, [] { return picture; }});
}

// Every ten seconds until it knows the time, say what it's waiting for, and then that it knows. Also how
// much memory is left: Wi-Fi needs a lot, and can't start without it.
static void sayHowItsGoing(time_t now) {
  static uint32_t said = 0;
  static bool done = false;
  if (done || (!now && millis() - said < 10000)) return;
  said = millis();
  done = now;
  Serial.printf("After %u seconds: %s. Free memory: %u, and the biggest piece is %u.\n", (unsigned)(said / 1000),
                now ? "it knows the time" : WiFi.status() == WL_CONNECTED ? "on Wi-Fi, and waiting to hear the time" : "waiting for Wi-Fi",
                (unsigned)ESP.getFreeHeap(), (unsigned)ESP.getMaxAllocHeap());
}

static bool isNight(time_t now) {
  if (!now) return false;
  tm t;
  localtime_r(&now, &t);
  const int starts = number("nightstarts"), ends = number("nightends");
  return starts > ends ? t.tm_hour >= starts || t.tm_hour < ends : t.tm_hour >= starts && t.tm_hour < ends;
}

void loop() {
  web.run();
  if (option("layout") != started) {
    Serial.println("Restarting, for the new layout.");
    delay(500);                                   // let the web page have its answer
    ESP.restart();
  }
  time_t now = time(nullptr);
  if (now < 1767225600) now = 0;                  // before 2026 means it hasn't heard yet
  sayHowItsGoing(now);
  static Show* shown = nullptr;
  static uint32_t drawn = 0;
  if (show->update(millis(), now)) {
    if (shown != show) glow.clear();
    shown = show;
    picture++;
  } else if (shown != show || (!redraw && !(glow.isFading() && millis() - drawn >= display::FRAME))) { delay(2); return; }
  redraw = false;
  drawn = millis();
  glow.update(show->board(), drawn);
  static int brightness = -1;
  const int b = number(isNight(now) ? "night" : "day");
  if (b != brightness) display::brightness(brightness = b);
  display::show(show->board(), glow, palette);
}
