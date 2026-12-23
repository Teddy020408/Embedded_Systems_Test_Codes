#include "ssd1306_128x32_display.h"
#include "QR.h"

#include "pico/stdlib.h"
#include "hardware/dma.h"

ssd1306_displays screens;

void dma_irq_handler(void){
    if (dma_channel_get_irq0_status(screens.dma_channel)) {
        dma_channel_acknowledge_irq0(screens.dma_channel);
        dma_interupt_ssd1306_display();
    }
}

void QR_Callback(void *data, int x, int y, bool dark){
    CommandCovert *Buffer = (CommandCovert *)data;

    uint8_t page = (y + 1) / 8;
    uint8_t mask = dark << ((y + 1) % 8);

    Buffer[(SSD1306_BUF_LEN / 4 * page) + x + 97].Struct.Data &= ~mask;
    ssd1306_Update_screen(0);
}

int main(){

    screens.D_C_PIN = 16;
    screens.MOSI_PIN = 19;
    screens.Reset_PIN = 20;
    screens.SCLK_PIN = 18;
    screens.display[0].SS_PIN = 17;

    ssd1306_Screens_init(&screens);

    irq_set_exclusive_handler(DMA_IRQ_0, dma_irq_handler);
    irq_set_enabled(DMA_IRQ_0, true);

    for (int x = 95; x < 128; x++){
        for(int y = 0; y < 4; y++){
            screens.display[0].Buffer[(y * SSD1306_BUF_LEN / 4) + x].Struct.Data = 0xFF;
        }
    }

    generate_QR_Code("Hello World!", QR_Callback, screens.display[0].Buffer);


    while(1){
        tight_loop_contents();
    }
}