# LED CA: a cellular automaton machine

![The Life clock on the panel](panel.png)

Runs cellular automata on a real LED panel whose edges wrap round, 64 × 64 or 96 × 64. It shows nothing but the cells. What it runs is called a show:

| Show | What it is |
|---|---|
| `clock` | The [torus clock](https://github.com/PaulBC/misc_scripts/blob/main/vibecode/life_clock/README.md#on-a-torus). It gets the time over Wi-Fi, runs Conway's Life forward to the right generation, and then makes one generation a second. |
| `weave` | Critters: two rows crossing two columns, from the [Critters Explorer](https://github.com/PaulBC/misc_scripts/blob/main/vibecode/critters-explorer.html). It repeats after 1,768,304 generations, about 31 hours. |
| `square` | Critters: a random 16 × 16 square let loose. |
| `B3/S23`, or any B/S rule without B0 | A random start. Once it only repeats itself, it starts again. |
| `panels` | A test picture, for checking that several panels are put together right. |
| `custom` | Your own rule and pattern, from the web page. |

It has a **web page** of its own, at `http://led-ca.local` for anybody on the same Wi-Fi. It has a live picture of the panel that you can draw on, in any of five states, with buttons to stop it, go one step at a time, clear it, and save what's there. You can also pick a show, paste in a rule and a pattern, and change the colors, brightness, speed, afterglow and time zone, and say how the display is put together. It remembers them after a power cut. There is no password, so don't open it to the internet.

It can be built three ways. They run the same program, and which one it is gets chosen on the web page. All of them can be tried in an emulator first.

| | Lights | Size | Made from | Steps |
|---|---|---|---|---|
| **Desk** | 64 × 64 | 16 cm square | The Apollo Automation M-1, a matched panel and controller | [HOWTO.md](HOWTO.md) |
| **Wall** | 64 × 64 | 32 cm square | A Waveshare controller and two 64 × 32 panels | [WALL.md](WALL.md) |
| **Wide** | 96 × 64 | 48 × 32 cm | The same controller and three panels. It has a different clock, which doesn't need to wrap round. | [WALL.md](WALL.md) |

**None of these has been tried on real hardware yet, so if you do, it's at your own risk.** [Read this first](HOWTO.md#before-you-go-on). It runs in Espressif's emulator, where it gets the time over Wi-Fi and shows the right second.

## On a PC

You need a C++ compiler, such as `g++` in Linux, macOS or Cygwin. From this folder:

```sh
g++ -O2 -std=c++17 -o panel pc/panel.cpp
./panel
```

That draws the clock in a terminal window, at the computer's own time. The window needs at least 64 columns, 34 rows and full color, as most terminals have now. Ctrl-C stops it.

| Try | For |
|---|---|
| `./panel weave` | another show |
| `./panel B36/S23` | a random start with any B/S rule |
| `./panel weave --speed 60` | 60 generations a second |
| `./panel --at 23:59:50` | the clock at another time of day |
| `./panel --speed 60` | the clock, a minute every second |
| `./panel --layout three` | the wide one, which needs 96 columns |
| `python3 pc/view.py ./panel --lines` | the same in a browser, as LEDs |

And to run the checks:

```sh
g++ -O2 -std=c++17 -o test pc/test.cpp
./test
python3 pc/layers.py
```

## In the emulator and on the panel

**[HOWTO.md](HOWTO.md) has every step**, from an empty Linux machine to a clock on your desk. In short:

```sh
pio run -e emulator                # build for Espressif's emulator
python3 pc/view.py                 # run it there, and see it at http://localhost:8064
python3 pc/view.py three           # the same with three panels (or two)

pio run -e emulator_wires_m1       # test the signal on the M-1's wires, with the real panel library
python3 pc/view.py wires m1

pio run -e m1_rev6 -t upload       # build and load onto an M-1 (or m1_rev4, which has other pins)
pio run -e waveshare -t upload     # or onto the Waveshare board
```

The emulator has no such panel, so the first build writes each picture to the console, and `pc/view.py` shows them in a browser. The second is an end-to-end test. The real panel library turns each picture into the signal for the wires, in memory, and sets up the chip's display hardware to send it. The emulator doesn't pass that signal on, so `src/display/pretend_panel.h` reads it from the same memory, looks up which pin each part goes to, and works out which lights would be lit, in what color and how brightly. It knows the board's wiring and how such panels work, and nothing about the program. For the Waveshare board's wires, use `emulator_wires_waveshare` and `wires waveshare`. When there's more than one panel, the browser draws a box round each. It can't show electrical trouble, and its clock may run slow.

Your Wi-Fi goes in `src/private.h`, which git ignores, and the rest of what you might change is on the web page. In the emulator that is at http://localhost:8065, and it forgets your choices each time it stops. That's why you can name the panels in the command.

## Your own rules and patterns

The rule and the pattern are separate. A pattern is RLE, up to the size of the panel, or the word `random`. If you leave the rule blank, it uses the one named in the RLE, or else Life. A cell is dark or one of four colors, which are states 1 to 4. These all work as rules:

| Rule | What it is |
|---|---|
| `B3/S23`, `B3/S2-i34q`, `MAP…` | Two states, including Hensel's letters and any table of 512 |
| `B2/S/C3`, `345/2/4` | Generations, up to 5 states |
| `M15,14,13,3,11,5,6,1,7,9,10,2,12,4,8,0` | 2 × 2 blocks. This one is Critters. |
| A whole Golly `.rule` file | `@TABLE` or `@TREE`, up to 5 states and 16,000 characters, with the Moore or von Neumann neighborhood |

A two-state rule can have a pattern in four colors. What lives is the same, and a new cell takes the color most of its parents have. If that's a tie, it takes the one color they lack. With `B3/S23` that is QuadLife.

A rule that lights up empty space isn't allowed, except for block rules that flash the whole background, as Critters does. For those, every other generation is shown inverted.

To try your own on a PC: `./panel --rule FILE --pattern FILE`.

## How the code is organized

Each folder is one part, and knows only about the ones in the last column. `python3 pc/layers.py` checks that it stays that way.

| In `src/` | What it does | Uses |
|---|---|---|
| `ca/` | Runs any cellular automaton, Life or not, on a board of W × H cells. It has no idea there's a display, a clock or a chip. | nothing |
| `clock/` | The Life clock: which generation shows which time, and how to get there. | `ca` |
| `shows/` | The things that can be shown, and when each one has a new picture. | `ca`, `clock` |
| `display/` | Lights up the live cells of a board. Only this part knows about panels, which way up they are, and pins. | `ca`, for the board |
| `web/` | The web page, and the server behind it. | `ca`, `shows`, `options.h` |
| `main.cpp` | Ties them together, and keeps the time over Wi-Fi. | all of them |

The board can be kept in two ways, and nothing outside `ca/` can tell which. Usually it's a plain grid. If you add `-DCELL_LIST` to the build, in `platformio.ini` or the `g++` line, it's a list of live cells, which never looks at empty space. That's the better way for a big, sparse board. On one this small, with a clock that fills a tenth of it, the grid is a little faster and takes less memory.

**To change something, look here first:**

| To | Change |
|---|---|
| Add a show | `makeShow`, at the end of `shows/shows.h` |
| Add another way to put panels together | the list in `display/panels.h`, which the web page picks up by itself |
| Use another controller board | its pins in `display/boards.h`, and a build in `platformio.ini` |
| Use panels with another kind of chip | `begin` in `display/display.h` |
| Use another size of board | `MAX_W` and `MAX_H` in `ca/grid.h`, if it's bigger than 96 × 64. The clock and the weave also need patterns that fit, in `clock/pattern.h` and `shows/patterns.h`. |
| Change what it starts with | `settings.h` |
| Add something to the web page | `options.h`, `web/page.h`, and `useOptions` in `main.cpp` |

<details><summary>Every file</summary>

| File | What it is |
|---|---|
| `src/ca/board.h` | The board that everything else uses, and one step of any rule |
| `src/ca/grid.h` | The usual way to keep a board: a byte for each cell |
| `src/ca/cell_list.h` | The other way: a list of the live cells |
| `src/ca/rules.h` | The kinds of rule, as tables, and how colors are passed on |
| `src/ca/read.h` | Turns text into rules and patterns, and says what's wrong with it |
| `src/clock/clock.h`, `pattern.h` | The clock, and its RLE for each size of board |
| `src/clock/marks.h` | Where the clock is at every ten minutes, so that it never has to run further than that to catch up. Made by `pc/marks.cpp`. |
| `src/shows/shows.h`, `patterns.h` | The shows, and the weave's RLE |
| `src/display/display.h` | What the rest of the program uses: `begin`, `brightness` and `show` |
| `src/display/panels.h`, `boards.h` | How the panels are put together, and each board's pins |
| `src/display/afterglow.h` | Cells that fade after they die, like an old screen |
| `src/display/panel_test.h` | The test picture, with a number and an arrow for each panel |
| `src/display/pretend_panel.h` | For the emulator: panels that decode the signal on the wires |
| `src/display/text.h` | The board as text, for a terminal or for `pc/view.py` |
| `src/web/web.h`, `page.h` | The web server, and its page |
| `src/options.h`, `settings.h` | What has been chosen, and what it starts with |
| `pc/panel.cpp`, `pc/view.py` | The display in a terminal, and in a browser |
| `pc/test.cpp`, `pc/layers.py` | The checks |

</details>

What might come next is in [IDEAS.md](IDEAS.md).

The M-1's pins are from [ESPHome](https://github.com/esphome/esphome), and the Waveshare board's are from [WLED](https://github.com/wled/WLED) and [AnimatedPixelClock](https://github.com/Keralots/AnimatedPixelClock), which agree. The panel is driven by [ESP32-HUB75-MatrixPanel-DMA](https://github.com/mrcodetastic/ESP32-HUB75-MatrixPanel-DMA).

Paul Callahan and Claude.

## License

[MIT](LICENSE). You can use it, change it and pass it on, as long as you keep the notice. It comes with no warranty.
