# Ideas for later

Nothing here is promised, or started. The first thing is to see it run on a real panel.

## Shows

- **A countdown when nothing more will happen.** Notice when a pattern has settled down, which means that it repeats with a low period: usually 1 or 2, but 3 if there's a pulsar. Then show a countdown on the display, and start again. At present a random show does notice that it's repeating, and starts again after about 5 seconds, but it gives no sign of it. Your own pattern never starts again. A lone glider going round the edges is a question: it repeats too, but not for 256 generations on a 64 × 64 board.
- **More cells than lights.** Run a board of 128 × 128 or 256 × 256, and have each light show the average of 2 × 2 or 4 × 4 cells. There would be room for Herschel conduits, and perhaps some of Dean Hickerson's period 30 constructions. Life is mostly empty, so a true average would be dim, and single cells need some help to be seen. A list of 8 × 8 boxes that skips any where nothing is changing would save a lot of work.
- **Patterns by name.** Keep several on the chip, each with its own button, and open an `.rle` or `.rule` file from the web page.

## How it looks

- **A slider for the afterglow,** with most of its travel at the short end.
- **Other phosphors.** Some fade fast and then linger, and some change color as they fade, like old radar screens.
- **Still against moving.** Show what hasn't changed for a while in a dim, deep red, and what's active brighter.

## Setting it up

- **Keep WLED's settings on an M-1.** If this used the same storage layout as the WLED that it comes with, each could keep its own settings while the other is loaded. It might also be able to use the Wi-Fi name and password that WLED already has, so that nobody would need to build them in.
- **A Life clock for WLED.** It would be one of WLED's effects, made from `src/ca` and `src/clock`. Later, perhaps the rules and patterns too.
- **A frame to print,** with a rim to protect the lights, and room behind for the controller.
