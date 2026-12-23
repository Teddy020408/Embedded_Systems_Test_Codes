#include <stdio.h>
#include "pico/stdlib.h"
#include "hardware/dma.h"
#include <string.h>

#include "ssd1306_128x32_display.h"
#include "Text.h"
#include "ProgressBar.h"

volatile ssd1306_displays screens;

#define Screen_MOSI                 19
#define Screen_SCLK                 18
#define Screen_DC                   16
#define Screen_RESET                2

#define Screen_1_SS                 14
#define Screen_2_SS                 15


void dma_irq_handler(void){
    uint32_t status = dma_hw->ints0;

    // deze if statement herhalen voor elke DMA channel die op deze interupt zit.
    // Het nummer  waar je mee bitshift is het kanaal die je controleert.
    if (status & (1u << screens.dma_channel)) {
        dma_hw->ints0 = (1u << screens.dma_channel);
        dma_interupt_ssd1306_display();
    }
}


void init_screens(ssd1306_displays *display){
    display->MOSI_PIN = Screen_MOSI;
    display->SCLK_PIN = Screen_SCLK;
    display->D_C_PIN = Screen_DC;
    display->Reset_PIN = Screen_RESET;

    display->display[0].SS_PIN = Screen_1_SS;
    display->display[1].SS_PIN = Screen_2_SS;
    
    ssd1306_Screens_init(display);
}


int main()
{
    stdio_init_all();

    init_screens(&screens);

    

    irq_set_exclusive_handler(DMA_IRQ_0, dma_irq_handler);
    irq_set_enabled(DMA_IRQ_0, true);

    int num = 100;

    char textbuffer[10] = " !\"#$%&'()";

    InitProgressBar(100, num, screens.display[1].Buffer);



    while (true){
    
        drawProgressBar(num,0);
        ssd1306_Update_screen(1);
        num++;
        if (num > 100){
            num = 0;
            
            WriteText(textbuffer,10,screens.display[0].Buffer + SSD1306_BUF_LEN/4);

            ssd1306_Update_screen(0);
            textbuffer[0] += 10;
            textbuffer[1] += 10;
            textbuffer[2] += 10;
            textbuffer[3] += 10;
            textbuffer[4] += 10;
            textbuffer[5] += 10;
            textbuffer[6] += 10;
            textbuffer[7] += 10;
            textbuffer[8] += 10;
            textbuffer[9] += 10;

            if (textbuffer[0] > 'z'){ 
                strcpy(textbuffer, " !\"#$%&'()");
            }
        }


        sleep_ms(10);

    }

}
