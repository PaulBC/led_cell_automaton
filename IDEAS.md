# Ideas for later

Nothing here is promised, or started. The first thing is to see it run on a real panel.

## Shows

- **A countdown when nothing more will happen.** Notice when a pattern has settled down, which means that it repeats with a low period: usually 1 or 2, but 3 if there's a pulsar. Then show a countdown on the display, and start again. The most it looks for could be a setting, and so could the length of the countdown. It should be 6, since that's the period of a pulsar and a blinker together. Anything higher, such as a pentadecathlon at 15 or a gun at 30, is worth watching, so leave it going.

  At present a random show does start again once it repeats, whatever the period, but it can take as long to notice as it took to settle, and it gives no sign. That's because it only compares with the board at generations 1, 2, 4, 8 and so on. Keeping a fingerprint of each of the last 6 boards would catch it at once. The old way would still cut off the higher periods, so it should go, or wait much longer. Your own pattern never starts again.
- **More cells than lights.** Run a board of 128 × 128 or 256 × 256, and have each light show the average of 2 × 2 or 4 × 4 cells. There would be room for Herschel conduits, and perhaps some of Dean Hickerson's period 30 constructions. Life is mostly empty, so a true average would be dim, and single cells need some help to be seen. A list of 8 × 8 boxes that skips any where nothing is changing would save a lot of work.
- **Patterns by name.** Keep several on the chip, each with its own button, and open an `.rle` or `.rule` file from the web page.
- **Clap to change it.** The M-1 can have a microphone added, on Rev6. Nothing fancy, just like a clapper switch: a clap starts a random show again, or goes on to the next show. Two claps in a row would be harder to set off by accident than one.

## How it looks

- **Tune the afterglow on the real panel.** It's only been judged in a browser. One goal is that a blinker should never look like a plus sign: the two cells that have just died must be plainly dimmer than the three that are alive. That depends on how far the light drops when a cell dies, which is `START` in `src/display/afterglow.h`. Check it at the night brightness too, where there are fewer levels to work with.
- **A slider for the afterglow,** with most of its travel at the short end.
- **Other phosphors.** Some fade fast and then linger, and some change color as they fade, like old radar screens.
- **Still against moving.** Show what hasn't changed for a while in a dim, deep red, and what's active brighter.

## Setting it up

- **Keep WLED's settings on an M-1.** If this used the same storage layout as the WLED that it comes with, each could keep its own settings while the other is loaded. It might also be able to use the Wi-Fi name and password that WLED already has, so that nobody would need to build them in.
- **A Life clock for WLED.** It would be one of WLED's effects, made from `src/ca` and `src/clock`. Later, perhaps the rules and patterns too.
- **A frame to print,** with a rim to protect the lights, and room behind for the controller.
