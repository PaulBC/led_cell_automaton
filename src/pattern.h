// Starting patterns, for a torus 64 by 64 or 96 by 64
#pragma once
#include "cells.h"

#if PANEL_W == 64

// The Life clock, from vibecode/life_clock/life-clock-torus-p86400.rle in PaulBC/misc_scripts
constexpr int CLOCK_START = 11 * 3600 + 50 * 60 + 6;      // generation 0 shows 11:50:06 AM

static const char CLOCK_RLE[] =
    "4$56bob2o$56b2obo3$16b2o$17bo26b2o$16bo19b2o2b2o2b2o2b2o$16b2o18bo3b2o2bo2bobo$14b2o3bo1"
    "4bobo9b3o$2b2o9bo2b4o14b2o10b2o$2bo2bo7b2obo$16bob2o5b2o$2bo2bo10bob2o5b2o24b3o$bo2bo8b2"
    "obo$bobo10bobo$2bo9bo3bobo2bo$12b5ob4o$2b2o5bo7bo$2b2o3b6ob2o3bo6b2o$6bo5bobob4o7bo$6bob"
    "2o2bobo9b3o$5b2obobob2o2bob2o4bo16bo18b3o$8bobo5b3o2bo19bo$4bobo2b2o9b2o19bo$2b5o$bo$2b2"
    "o29b2o28bo$obo26b2obo2bob2o24bo$2bo26bo4bo2b2o2b2o$2b2o29bo8bo$23b2o5bobo7bo19b2o$16bobo"
    "4b2o12bo2b2o18bo$15b3o19b3o3bo14bobo$14b4o13bob2o5b4o14b2o$13bobo15b2obo2b2obo6b2o$4b2o7"
    "bobo18bobobobob2o3b2o$3bo2bo7bo6b2o8b3ob2o3bob2o$3bobo2bo12bobo6bo3bo2bo2bo$4bo18bo6b3ob"
    "3obobo$5b2obo14b2o11b2o2bobo$7bo20b4obo6bob3o$27bo3b4ob4o5bo$27b2o5bobo7b2o4b2o$10bo22b2"
    "obob2o11bo$10b3o23bo2bo8b3o$13bo22b3o9bo$12b2o22bo2$30b2o2b3o14b2o$15b2o13b2o3b2o10b2o4b"
    "4o$14bo2bo18bo2bo7b2o2b2ob3o$15b2o17bobob2o11bo$33bob2o$33bo4b2o$34b3obo$27b2o7bobo4b3o$"
    "27bo9bo$28b3o$30bo!";

// Critters: two rows crossing two columns, from vibecode/critters-explorer.html in PaulBC/misc_scripts. Period 1,768,304.
static const char WEAVE_RLE[] =
    "7bo2bo7$24bo2bo28bo$15bo12bobo16bo14bo$15bo12bobo16bo14bo$24bo2bo28bo5$8b2o30b2o8$8b2o$3"
    "9bo2bo3$39bo2bo$40b2o$7bo2bo$40b2o9$21bo7bo21bo$15bo30bo5bo2bo6bo$15bo30bo5bo2bo6bo$21bo"
    "7bo21bo5$40b2o$7bo2bo6$8b2o$40b2o4$7bo2bo$8b2o3$40b2o!";

#elif PANEL_W == 96

// A Life clock that fits without wrapping round, from vibecode/life_clock/more/life-clock-minimal-flipped-p86400.rle
// in PaulBC/misc_scripts. It reads in the same way, but its boxes are in other places.
constexpr int CLOCK_START = 11 * 3600 + 57 * 60 + 11;     // generation 0 shows 11:57:11 AM

static const char CLOCK_RLE[] =
    "4$26b2ob2o39b2o$25bobob2o38bobo$25bo41b3o$21bob2ob7o21b2o7b2obo3bo$21b2obobo6bo20bo7bobob2ob2o$8"
    "b2o16bob2o2b2o22bob2o2bo$9bo15b2ob2o25b2obobob2ob2ob2obo$7bo52bo6b2ob2o$7b2o42b2obob2ob2o$51bob3"
    "o2$37b2o13b2o$28b2o7bo14bo$28b2o5bobo3b2o7bobo$35b2o4b2o7b2o$73b2o$73b2o$41b3o21bo$42b2o20bob2o1"
    "6b2o$18bo20b2o23bo2bo15bo2bo$18bo20b3o12b2o9b3o16bobo$18bo6b2o13bobo10bo2bo14b2o8b3o2bob2o$26bo1"
    "4b2o10bobo15bobo6bo6bobo$23b3o28bob2o15bo6b2ob2o$7bo2b2o11bo12bo18b3o15b2o8b2ob3o$6bo3b2o2b2o20b"
    "o19b2o20b4ob3o3bo$6bo7b2o20bo40bo3bo2bob4o$7b4o66b2o7bo$20b2o23b2o13bo22b2obob2o$21bo22b3o13b3o2"
    "3bo2bo$19bo19b2o2bobo2bo2b2o10bo21b2obo$19b2o18bo3b2o2b2o2b2o9b2o22bo$17b2o3bo14bobo7b2o37bo$16b"
    "o2b4o14b2o41b2o2bobo$16b2obo45b2o13b2o2bo2bo$17bobob2o5b2o34bo2bo18bob2o$16bo2bob2o5b2o24b3o8b2o"
    "17bobob2o$16b2obo63bob2o$19bo63bo3b3o$19bobo62bobo2bo$20b2o55b2o6b2o$77bo$29b2o47b3o$30bo49bo$27"
    "b3o$27bo16bo$44bo$44bo2$38bobo$37bo$32b2o2bo4bo$32b2obo2bob2o$36b2o!";

// The same weave with a third column. Its period is the same.
static const char WEAVE_RLE[] =
    "7bo2bo60bo2bo7$24bo2bo28bo31bo2bo$15bo12bobo16bo14bo16bo12bobo$15bo12bobo16bo14bo16bo12bobo$24bo"
    "2bo28bo31bo2bo5$8b2o30b2o30b2o8$8b2o62b2o$39bo2bo3$39bo2bo$40b2o$7bo2bo60bo2bo$40b2o9$21bo7bo21b"
    "o33bo7bo$15bo30bo5bo2bo6bo16bo$15bo30bo5bo2bo6bo16bo$21bo7bo21bo33bo7bo5$40b2o$7bo2bo60bo2bo6$8b"
    "2o62b2o$40b2o4$7bo2bo60bo2bo$8b2o62b2o3$40b2o!";

#else
#error "There are patterns for panels 64 and 96 wide"
#endif
