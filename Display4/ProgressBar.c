#include <stdio.h>
#include <stdint.h>

#include "ProgressBar.h"
#include "ssd1306_128x32_display.h"

volatile ProgressBar Bars[MaxBars];
volatile int BarsInited = 0;


int GetArrId(int pixel){
    if (pixel < 3){
        return pixel;
    }
    else if (pixel > 124){
        return pixel - 121;
    }
    else {
        return 4;
    }
}

void InitProgressBar(int max, int value, CommandCovert *Buffer){
    
    Bars[BarsInited].Buffer = Buffer;
    Bars[BarsInited].max = max;

    int fullDraw = value * 122 / max +3;
    Bars[BarsInited].Drawn_pixels = fullDraw;
    
    for (int i = 0; i < fullDraw; i++){
        Bars[BarsInited].Buffer[i].Struct.Data = ProgressBarDataFull[GetArrId(i)];
    }
    for (int i = fullDraw; i < 128; i++){
        Bars[BarsInited].Buffer[i].Struct.Data = ProgressBarDataEmpty[GetArrId(i)];
    }

    Bars[BarsInited].Drawn_pixels = fullDraw;

    BarsInited++;
}

void drawProgressBar(int value, int BarId){
    int fullDraw = value * 127 / Bars[BarId].max +0;

    if (fullDraw > Bars[BarId].Drawn_pixels){
        for (int i = Bars[BarId].Drawn_pixels; i < fullDraw; i++){
            Bars[BarId].Buffer[i].Struct.Data = ProgressBarDataFull[GetArrId(i)];
        }
    }
    else {
        for (int i = Bars[BarId].Drawn_pixels; i > fullDraw; i--){
            Bars[BarId].Buffer[i].Struct.Data = ProgressBarDataEmpty[GetArrId(i)];
        }
    }

    Bars[BarId].Drawn_pixels = fullDraw;
}
