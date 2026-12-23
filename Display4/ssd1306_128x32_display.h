#ifndef _H_SSD1306_128X32_DISPLAY_

#define _H_SSD1306_128X32_DISPLAY_

#include <stdint.h>

#define Screen_Count 2


#define SSD1306_WIDTH  128
#define SSD1306_HEIGHT 32
#define SSD1306_PAGE_LEN (SSD1306_WIDTH * SSD1306_HEIGHT / 2)

#define SSD1306_BUF_LEN (SSD1306_WIDTH * SSD1306_HEIGHT / 8) // 512 bytes

#define TX_TOTAL_LEN (6 + SSD1306_BUF_LEN)

typedef struct{
    uint8_t Data;
    uint8_t Type;
} Command;

typedef union {
    Command Struct;
    uint16_t send;
} CommandCovert;


typedef struct{
    uint8_t SS_PIN;
    CommandCovert InitSequence[6];
    CommandCovert Buffer[SSD1306_BUF_LEN];
    uint8_t NeedsUpdate;
} screen;

typedef struct {
    uint8_t SCLK_PIN;
    uint8_t MOSI_PIN;
    uint8_t D_C_PIN;
    uint8_t Reset_PIN;
    screen display[Screen_Count];
    int dma_channel;
} ssd1306_displays;

// Let op is een Blocking functie!!
// Dus niet in interupt aanroepen!!
void screens_reset();

void ssd1306_Update_screen(uint8_t ScreenId);

void ssd1306_Screens_init(ssd1306_displays *data);

void dma_interupt_ssd1306_display();
void timer_interupt_ssd1306_display();

#endif