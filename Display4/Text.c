
#include <stdint.h>

#include "Text.h"
#include "font.h"
#include "ssd1306_128x32_display.h"

void WriteText(volatile char *text, int textlen, CommandCovert *buffer){
    for (int i = 0; i < textlen; i++){
        unsigned char fontnum = (int)*(text+i)-32;

        const unsigned char *letter = font8x8_basic[fontnum];

        buffer[0].Struct.Data = letter[0];
        buffer[1].Struct.Data = letter[1];
        buffer[2].Struct.Data = letter[2];
        buffer[3].Struct.Data = letter[3];
        buffer[4].Struct.Data = letter[4];
        buffer[5].Struct.Data = letter[5];
        buffer[6].Struct.Data = letter[6];
        buffer[7].Struct.Data = letter[7];

        buffer += 8;
    }
}
