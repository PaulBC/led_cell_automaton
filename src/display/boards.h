// Which of the chip's pins goes to which wire of the panel, for each controller board.
#pragma once
#include <ESP32-HUB75-MatrixPanel-I2S-DMA.h>

//                                       r1  g1  b1  r2  g2  b2  a   b   c   d   e   lat oe  clk
#if defined(M1_REV6)                       // Apollo M-1, the one sold now
static HUB75_I2S_CFG::i2s_pins boardPins{1,  5,  6,  7,  13, 9,  16, 48, 47, 21, 38, 8,  4,  18};
#elif defined(M1_REV4)                     // Apollo M-1, older
static HUB75_I2S_CFG::i2s_pins boardPins{42, 41, 40, 38, 39, 37, 45, 36, 48, 35, 21, 47, 14, 2};
#elif defined(WAVESHARE)                   // Waveshare ESP32-S3-RGB-Matrix
static HUB75_I2S_CFG::i2s_pins boardPins{4,  5,  6,  7,  15, 16, 18, 8,  3,  42, 9,  40, 2,  41};
#else
#error "Say which board this is, as in platformio.ini"
#endif
