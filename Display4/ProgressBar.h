#ifndef _H_ProgressBar_
#define _H_ProgressBar_

#include <stdint.h>
#include "ssd1306_128x32_display.h"

#define MaxBars 2

typedef struct {
    int max;
    int Drawn_pixels;
    CommandCovert *Buffer;
} ProgressBar;

static const uint8_t ProgressBarDataFull[] = {
    0b00011000,
    0b00100100,
    0b01011010,
    0b10111101,
    0b01011010,
    0b00100100,
    0b00011000
};

static const uint8_t ProgressBarDataEmpty[] = {
    0b00011000,
    0b00100100,
    0b01000010,
    0b10000001,
    0b01000010,
    0b00100100,
    0b00011000
};

void InitProgressBar(int max, int value, CommandCovert *Buffer);
void drawProgressBar(int value, int BarId);

#endif