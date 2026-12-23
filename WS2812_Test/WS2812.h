#ifndef _H_WS2812_

#define _H_WS2812_

#include <stdint.h>
#include "hardware/pio.h"

#define BITS_PER_LED 24
#define LedStripCount 1

typedef struct {
    uint8_t unused;
    uint8_t b;
    uint8_t r;
    uint8_t g;
} PixelColor;

typedef struct {
    uint8_t gpio;
    int Led_Count;
    uint8_t Needs_Update;
    pio_sm_config StateMachineConfig; // Opslaan is sneller dan elke keer opniuw te berekenen
    PixelColor *Buffer;
} ledstrip;

typedef struct {
    PIO pio;
    uint8_t statemachine;
    uint8_t offset;
    ledstrip strips[LedStripCount];
} WS2812_Ledstrips ;

void update_strip(uint8_t LedStripId);
void WS2812_Ledstrips_Init(WS2812_Ledstrips *Data);
void dma_irq_handler_WS2812(void);
void Start_dma_transfer(uint8_t LedStripId);
void timer_irq_handler(void);

#endif