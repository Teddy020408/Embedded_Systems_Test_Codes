#ifndef _Text_H_
#define _Text_H_

#include <stdint.h>

#include "ssd1306_128x32_display.h"

void WriteText(volatile char *text, int textlen, CommandCovert *buffer);

#endif