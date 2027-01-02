// Starting patterns for the shows, apart from the clock
#pragma once

// Critters: two rows crossing two columns, for a board 64 by 64, from vibecode/critters-explorer.html in
// PaulBC/misc_scripts. Period 1,768,304.
static const char WEAVE_64x64[] =
    "7bo2bo7$24bo2bo28bo$15bo12bobo16bo14bo$15bo12bobo16bo14bo$24bo2bo28bo5$8b2o30b2o8$8b2o$3"
    "9bo2bo3$39bo2bo$40b2o$7bo2bo$40b2o9$21bo7bo21bo$15bo30bo5bo2bo6bo$15bo30bo5bo2bo6bo$21bo"
    "7bo21bo5$40b2o$7bo2bo6$8b2o$40b2o4$7bo2bo$8b2o3$40b2o!";

// The same with a third column, for 96 by 64. Its period is the same.
static const char WEAVE_96x64[] =
    "7bo2bo60bo2bo7$24bo2bo28bo31bo2bo$15bo12bobo16bo14bo16bo12bobo$15bo12bobo16bo14bo16bo12bobo$24bo"
    "2bo28bo31bo2bo5$8b2o30b2o30b2o8$8b2o62b2o$39bo2bo3$39bo2bo$40b2o$7bo2bo60bo2bo$40b2o9$21bo7bo21b"
    "o33bo7bo$15bo30bo5bo2bo6bo16bo$15bo30bo5bo2bo6bo16bo$21bo7bo21bo33bo7bo5$40b2o$7bo2bo60bo2bo6$8b"
    "2o62b2o$40b2o4$7bo2bo60bo2bo$8b2o62b2o3$40b2o!";
