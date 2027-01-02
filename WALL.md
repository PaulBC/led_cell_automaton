# The bigger ones: 32 cm square, or 48 by 32

![Two panels make a square, and three make a wide one](panels.png)

These are made from ordinary panels of 64 × 32 lights, 5 mm apart, and a controller board from Waveshare. They run the same program as the small one. The top row is the clock, and the bottom row is the test picture that tells you whether you've put it together right. The thin blue boxes are only in the emulator.

| | Lights | Size | Panels | Parts, in January 2027 |
|---|---|---|---|---|
| **Wall** | 64 × 64 | 32 × 32 cm (12.6 in) | 2 | About $69 and a power supply |
| **Wide** | 96 × 64 | 48 × 32 cm (18.9 × 12.6 in) | 3, standing on end | About $91 and a power supply |

The wall one shows the same clock as the [small one](HOWTO.md), twice the size. The wide one has room for a [different clock](https://github.com/PaulBC/misc_scripts/blob/main/vibecode/life_clock/README.md#all-the-versions) that doesn't have to wrap round the edges. Its boxes are in other places, so it has [its own key](#reading-the-wide-clock).

> **Nobody has built either of these.** The real panel library's signal, decoded as panels would, gives the right picture for both, and that's all that has been tested. **You do this at your own risk**, and [the same warnings](HOWTO.md#before-you-go-on) apply, with one more: you'll be connecting a power supply to bare terminals. If you haven't done that before, get help from someone who has.

## See it first

Do [parts 1 and 2 of the how-to](HOWTO.md). Then stop the emulator, and start it again with the number of panels:

```sh
python3 pc/view.py two      # the wall one
python3 pc/view.py three    # the wide one
```

It starts with one panel, and restarts with the others as soon as its web page is up. The picture at http://localhost:8064 has a thin box round each panel, and a click hides the boxes.

To test the signal on the wires of the Waveshare board too, stop that one and run this. It has two panels unless you add `three`. The clock may run slow in it.

```sh
pio run -e emulator_wires_waveshare
python3 pc/view.py wires waveshare
```

## What to buy

- **[Waveshare ESP32-S3-RGB-Matrix](https://www.waveshare.com/esp32-s3-rgb-matrix.htm)**, the controller. $24.99.
- **[Waveshare RGB-Matrix-P5-64x32](https://www.waveshare.com/rgb-matrix-p5-64x32.htm)**, two or three of them. $21.99 each. They come with a data cable about 30 cm long and a power lead.
- **Power at 5 volts.** Waveshare asks for 4 amps for each panel, so 8 amps for two or 12 for three. That's for every light on at full white. A clock uses a small part of it, but the web page can turn everything on.
- **A USB-C cable that carries data**, to load the program.

Other panels of 64 × 32 should work if they say **HUB75** and **1/16 scan**. Outdoor ones often have another scan and won't.

## Put it together

Each panel has two data connectors on the back, one in and one out. Arrows usually show which way the data goes.

1. **Lay the panels face down.** For the wall one, put one above the other, with the second turned upside down. For the wide one, stand all three on end side by side, with the middle one turned the other way from its neighbors. Turning every other panel brings the end of one next to the start of the next, so that the short cables reach.
2. **Connect the data.** The controller goes to the first panel's input. Then run a cable from each panel's output to the next one's input. From the front, the first panel is the top one, or the one on the left.
3. **Connect the power, with nothing plugged in.** Every panel needs its own power lead, as well as the data cable. **Check plus and minus on every connection before you turn it on. Backwards can ruin a panel.** Follow [Waveshare's instructions](https://docs.waveshare.com/ESP32-S3-RGB-Matrix/Instructions-For-Use) for powering the controller and the panels together.

If you'd rather have them all the same way up, with longer cables, that's fine. You can tell the program about it below.

## Load it

Make `src/private.h` with your Wi-Fi name and password, as in [part 4 of the how-to](HOWTO.md#4-load-it).

**Loading mode:** unplug the board, hold down **BOOT** while you connect its USB port to your computer, and let go.

In plain Linux:

```sh
pio run -e waveshare -t upload
```

On Windows, build it with `pio run -e waveshare` and then load `.pio/build/waveshare/firmware.factory.bin` from a browser, just as in the how-to. Delete the copy afterwards, because **your Wi-Fi password is in it**.

Then press **RESET**. To go back to what was on the board, use [Waveshare's firmware](https://github.com/waveshareteam/ESP32-S3-RGB-Matrix/tree/main/firmware).

## Check the panels

It starts out set for two panels. Open **http://led-ca.local**, and then **How the display is put together**. If you have three, choose that first, and wait for it to restart.

Press **Check the panels**. You should see what's in the bottom row of the picture at the top: numbers in order, and every arrow pointing up. Buttons for fixing it appear on the web page.

| What you see | What to do |
|---|---|
| An arrow pointing down | Press the button to turn that number round, or turn the panel. |
| The numbers in another order | Press the buttons to swap them until they're right, or move the cables. |
| One panel dark, and all those after it | Check the cable into the first dark one: is it from an output to an input? |
| One panel dark, and the next one fine | Check that one's power. |
| Lines or a scramble on every panel | Check that you chose the right number of panels. If you did, they may not be 1/16 scan, or may have another kind of chip. There's a note about that in `src/display/display.h`, next to `cfg.clkphase`. |
| Flickering, or the board restarting | It may be short of power. Turn the brightness down and see if that helps. |

It remembers all of this. Then press **Life clock**, and set the time zone and brightness.

## Reading the wide clock

![The key to the wide clock](key-wide.png)

The clock has eight boxes, outlined here in red. The five around the left end are the hours and AM or PM, apart from the one with three dots below it, which is minutes. Dots above a box mean hours, and dots below mean minutes. Two boxes have no dots: the hours box on the right of that group, and the big minutes box by the gun, at the far right.

Match each shape in the key, and add up the hours and then the minutes. An hour of 0 means 12. The box with three dots above is empty for AM and has a boat for PM.

In the picture it's 11:57 AM: 6 + 4 + 1 hours, and 40 + 10 + 5 + 2 minutes. Like the other clock, it can be a few minutes late with the hour.

---

[Back to the how-to](HOWTO.md)
