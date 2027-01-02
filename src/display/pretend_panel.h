// A pretend M-1 panel, for the emulator, which has no panel of its own.
//
// The program and the panel library run just as they do on the real thing. The library leaves the
// signal for the panel's wires in memory, and the chip's display hardware sends it out over and
// over. This reads that hardware's registers to find the signal and the pins it goes to, and then
// does what a panel does with it. It isn't told anything about the picture.
//
// What it can't show: electrical trouble, such as a clock too fast for the cable, and the wake-up
// call that some panels need, which is over before the display hardware starts.
#pragma once
#include <Arduino.h>
#include <hal/dma_types.h>
#include <math.h>
#include <soc/gdma_reg.h>
#include <soc/gpio_reg.h>
#include <soc/gpio_sig_map.h>
#include <soc/lcd_cam_reg.h>
#include <soc/soc.h>
#include <string>
#include <vector>
#include <sys/time.h>
#include "panels.h"

// The panels' side. Half of the rows are lit in turn, each with its partner in the other half. What
// comes out of one panel goes into the next, so the first thing sent ends up in the last one.
class PretendPanel {
 public:
  enum { RGB = 63, ROW = 6, LAT = 1 << 11, OE = 1 << 12 };   // wires: R1 G1 B1 R2 G2 B2 A B C D E LAT OE

  void start() { std::fill(lit.begin(), lit.end(), 0); on = total = 0; }

  void clock(uint16_t wires) {
    const int r = wires >> ROW & (SCAN - 1);
    const bool lights = !(wires & OE);
    if (r != row || !lights) { finish(); row = r; }
    on += lights;
    total++;
    shifted[at] = wires & RGB;                    // each clock pushes the rest along by one
    if (++at == LONG) at = 0;
    if (wires & LAT) {                            // the lights now show what has been shifted in
      finish();
      for (int i = 0; i < LONG; i++) latched[i] = shifted[(at + i) % LONG];
    }
  }

  // how long each light was on, as a share of the longest it could be
  float light(int x, int y, int color) const { return total ? lit[(y * W + x) * 3 + color] * float(SCAN) / total : 0; }
  uint32_t clocks() const { return total; }
  void finish() {
    if (on) {
      for (int i = 0; i < LONG; i++) {
        for (int c = 0, bits = latched[i]; bits; c++, bits >>= 1)
          if (bits & 1) shine(layout->places[layout->count - 1 - i / layout->across], i % layout->across, row + (c < 3 ? 0 : SCAN), c % 3);
      }
    }
    on = 0;
  }

 private:
  const int SCAN = layout->down / 2, LONG = layout->across * layout->count;
  // Where a light is on the wall. These panels are put together just as the layout says, whatever the web
  // page has been told about them, so a mistake there shows.
  void shine(const Panel& p, int u, int v, int color) {
    int x = u, y = v, wide = layout->across, high = layout->down;
    for (int t = 0; t < p.turn; t++) {            // a quarter turn clockwise
      const int was = x;
      x = high - 1 - y;
      y = was;
      std::swap(wide, high);
    }
    lit[((p.y + y) * W + p.x + x) * 3 + color] += on;
  }
  std::vector<uint8_t> shifted = std::vector<uint8_t>(LONG), latched = shifted;
  std::vector<uint16_t> lit = std::vector<uint16_t>(W * H * 3);
  uint32_t at = 0, on = 0, total = 0;
  int row = 0;
};

// The cable: what the chip's display hardware is sending, and where.
class PanelCable {
 public:
  // The wiring of the M-1 Rev6, and of Waveshare's ESP32-S3-RGB-Matrix. This is on purpose not shared with boards.h, so that
  // a program with the wrong pins looks wrong.
  enum { CLK = 13, WIRES = 14 };
  static const char* name(int wire) {
    static const char* names[] = {"R1", "G1", "B1", "R2", "G2", "B2", "A", "B", "C", "D", "E", "LAT", "OE", "CLK"};
    return names[wire];
  }
  static int pin(int wire) {
#ifdef WAVESHARE
    static const uint8_t pins[] = {4, 5, 6, 7, 15, 16, 18, 8, 3, 42, 9, 40, 2, 41};
#else
    static const uint8_t pins[] = {1, 5, 6, 7, 13, 9, 16, 48, 47, 21, 38, 8, 4, 18};
#endif
    return pins[wire];
  }

  // See where each of the 16 signals goes. Returns the wires that get none, one bit each.
  int connect() {
    int missing = 0;
    memset(low, 0, sizeof low);
    memset(high, 0, sizeof high);
    for (int w = 0; w < WIRES; w++) {
      const uint32_t route = REG_READ(GPIO_FUNC0_OUT_SEL_CFG_REG + 4 * pin(w));
      const int signal = (int)(route & 511) - LCD_DATA_OUT0_IDX;
      if (w == CLK) {
        if ((route & 511) != LCD_PCLK_IDX) missing |= 1 << w;
      } else if (signal < 0 || signal > 15) {
        missing |= 1 << w;
      } else {
        const bool inverted = route >> 9 & 1;
        for (int v = 0; v < 256; v++) (signal < 8 ? low : high)[v] |= ((v >> (signal & 7) & 1) ^ inverted) << w;
      }
    }
    return missing;
  }

  // The pieces of memory that are being sent round and round, in order. The program can change them
  // at any moment, which breaks the ring, so nothing here follows it for more than MOST steps.
  struct Ring { const dma_descriptor_t *first, *last; int count; };
  enum { MOST = 10000 };
  static bool live(Ring& ring) {
    for (int channel = 0; channel < 5; channel++) {
      const uint32_t next = channel * 0xC0;
      if ((REG_READ(GDMA_OUT_PERI_SEL_CH0_REG + next) & 63) != 5) continue;   // 5 is the display hardware
      const uint32_t start = REG_READ(GDMA_OUT_LINK_CH0_REG + next) & GDMA_OUTLINK_ADDR_CH0_V;
      if (!start) continue;
      // After a change of picture, the old ring leads to the new one. So go on until it repeats.
      const dma_descriptor_t *slow = (const dma_descriptor_t*)(uintptr_t)(0x3FC00000 | start), *fast = slow;
      int steps = 0;
      do {
        slow = slow->next;
        fast = fast->next ? fast->next->next : nullptr;
        if (!slow || !fast || ++steps > MOST) return false;
      } while (slow != fast);
      // start from the lowest in memory, so that it's the same one every time
      ring = {slow, slow, 0};
      const dma_descriptor_t* d = slow;
      do {
        if (d->next < ring.first || !ring.count) ring.first = d->next, ring.last = d;
        d = d->next;
        if (!d || ++ring.count > MOST) return false;
      } while (d != slow);
      return true;
    }
    return false;
  }

  // Send one whole refresh to the panel. Returns false if the picture was changed meanwhile.
  bool send(const Ring& ring, PretendPanel& panel) const {
    send1(ring.last, panel);                      // the panel still holds the end of the last refresh
    panel.start();
    const dma_descriptor_t* d = ring.first;
    for (int n = ring.count; n; n--) { send1(d, panel); d = d->next; }
    panel.finish();
    return d == ring.first;
  }

  static uint32_t clocksPerSecond() {
    const uint32_t divider = REG_READ(LCD_CAM_LCD_CLOCK_REG) >> LCD_CAM_LCD_CLKM_DIV_NUM_S & 255;
    return 160000000 / (divider ? divider : 256);
  }

 private:
  uint16_t low[256], high[256];                   // from the chip's signals to the panel's wires
  void send1(const dma_descriptor_t* d, PretendPanel& panel) const {
    const uint16_t* word = (const uint16_t*)d->buffer;
    for (int n = d->dw0.length / 2; n; n--, word++) panel.clock(low[*word & 255] | high[*word >> 8]);
  }
};

// Watch the panel, and write what it looks like to the console for pc/view.py: LIGHT, and then for
// each dot a period if it's dark, or else its red, green and blue as two hex digits each. Those are
// square roots, so that dim ones keep some detail.
class PanelWatcher {
 public:
  void look() {
    tellTime();
    PanelCable::Ring ring;
    if (!PanelCable::live(ring)) return;
    // Decoding is a lot of work for the emulator, so do it when there is a new picture, and
    // otherwise every five seconds, in case the old one was altered.
    if (ring.first == decoded && millis() - decodedAt < 5000) return;
    const int missing = cable.connect();
    if (missing != reported) {
      for (int w = 0; w < PanelCable::WIRES; w++)
        if (missing >> w & 1) Serial.printf("Pretend panel: no signal on %s, which is pin %d\n", PanelCable::name(w), PanelCable::pin(w));
      if (!missing) Serial.println("Pretend panel: all 14 wires have a signal");
      reported = missing;
    }
    if (missing >> PanelCable::CLK & 1) return;
    if (!cable.send(ring, panel)) return;         // it will look again in a moment
    decoded = ring.first;
    decodedAt = millis();
    const uint32_t perSecond = PanelCable::clocksPerSecond() / panel.clocks();
    if (perSecond != rate) Serial.printf("Pretend panel: refreshed %u times a second\n", (unsigned)(rate = perSecond));

    int lit = 0;
    for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) lit += panel.light(x, y, 0) + panel.light(x, y, 1) + panel.light(x, y, 2) > 0;
    std::string text = "LIGHT ";
    text.reserve(text.size() + W * H + 5 * lit + 1);     // no more than it needs, since memory is short
    uint32_t sum = 0;
    for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) {
      int c[3];
      for (int k = 0; k < 3; k++) {
        const float light = panel.light(x, y, k);
        c[k] = light > 0 ? constrain((int)lroundf(255 * sqrtf(light)), 1, 255) : 0;
      }
      char dot[7] = ".";
      if (c[0] | c[1] | c[2]) snprintf(dot, sizeof dot, "%02x%02x%02x", c[0], c[1], c[2]);
      text += dot;
      sum = (sum ^ (c[0] << 16 | c[1] << 8 | c[2])) * 16777619u + 1;
    }
    if (sum == shown) return;
    shown = sum;
    text += '\n';
    Serial.write((const uint8_t*)text.data(), text.size());
  }

 private:
  PanelCable cable;
  PretendPanel panel;
  int reported = -1;
  uint32_t rate = 0, shown = 0, decodedAt = 0, toldAt = 0;
  const dma_descriptor_t* decoded = nullptr;

  // What time the chip thinks it is, for pc/view.py to check, since the emulator can run slow
  void tellTime() {
    timeval t;
    gettimeofday(&t, nullptr);
    if (t.tv_sec < 1767225600 || millis() - toldAt < 5000) return;
    toldAt = millis();
    Serial.printf("TIME %lld\n", t.tv_sec * 1000LL + t.tv_usec / 1000);
  }
};

inline void watchPretendPanel() {
  Serial.updateBaudRate(2000000);
  xTaskCreatePinnedToCore([](void*) {
    static PanelWatcher& watcher = *new PanelWatcher;
    for (;;) { watcher.look(); vTaskDelay(pdMS_TO_TICKS(20)); }
  }, "pretend panel", 4096, nullptr, 1, nullptr, 0);
}
