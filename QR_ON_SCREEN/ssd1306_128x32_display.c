#include <stdio.h>
#include <string.h>
#include "pico/stdlib.h"
#include "hardware/pio.h"
#include "hardware/dma.h"
#include "hardware/gpio.h"

#include "ssd1306_128x32_display.h"
#include "SPI.pio.h"

volatile uint8_t init_busy;
volatile uint8_t init_Id;
PIO pio = pio0;
uint sm = 1;
volatile int dma_channel_Display;
volatile ssd1306_displays *Displays;
volatile uint8_t dma_busy_display;


#define DC_COMMAND 0
#define DC_DATA    1

#define SPI_COMMAND(dc, byte) (uint16_t)( \
    (((uint16_t)(dc)   & 0x01) << 8) | \
    (((uint16_t)(byte)       ) << 0)    \
)

const uint16_t init_sequence[] = {
    SPI_COMMAND(DC_COMMAND, 0xAE), // Display uit
    SPI_COMMAND(DC_COMMAND, 0xD5), // Clock divide
    SPI_COMMAND(DC_COMMAND, 0x80), //
    SPI_COMMAND(DC_COMMAND, 0xA8), // 32 rows
    SPI_COMMAND(DC_COMMAND, 0x1F), //
    SPI_COMMAND(DC_COMMAND, 0xD3), // Display offset
    SPI_COMMAND(DC_COMMAND, 0x00), //
    SPI_COMMAND(DC_COMMAND, 0x40), // Start line
    SPI_COMMAND(DC_COMMAND, 0x8D), // Charge pump
    SPI_COMMAND(DC_COMMAND, 0x14), //
    SPI_COMMAND(DC_COMMAND, 0x20), // Horizontal addressing
    SPI_COMMAND(DC_COMMAND, 0x00), //
    SPI_COMMAND(DC_COMMAND, 0xA1), // Segment remap
    SPI_COMMAND(DC_COMMAND, 0xC8), // COM scan direction
    SPI_COMMAND(DC_COMMAND, 0xDA), // COM pins
    SPI_COMMAND(DC_COMMAND, 0x02), //
    SPI_COMMAND(DC_COMMAND, 0x81), // Contrast
    SPI_COMMAND(DC_COMMAND, 0xFF), //
    SPI_COMMAND(DC_COMMAND, 0xD9), // Pre-charge
    SPI_COMMAND(DC_COMMAND, 0xF1), //
    SPI_COMMAND(DC_COMMAND, 0xDB), // VCOM level
    SPI_COMMAND(DC_COMMAND, 0x40), //
    SPI_COMMAND(DC_COMMAND, 0xA4), // Display follows RAM
    SPI_COMMAND(DC_COMMAND, 0xA6), // Normal display
    SPI_COMMAND(DC_COMMAND, 0xAF)  // Display aan
};

void init_pio(ssd1306_displays *data){
    uint offset = pio_add_program(pio, &SPI_PIO_SCREENS_program);

    float clk_div = 10.0f;

    pio_sm_config c = SPI_PIO_SCREENS_program_get_default_config(offset);

    pio_gpio_init(pio, data->MOSI_PIN);
    pio_gpio_init(pio, data->SCLK_PIN);
    pio_gpio_init(pio, data->D_C_PIN);

    pio_sm_set_consecutive_pindirs(pio, sm, data->MOSI_PIN, 1, true);
    pio_sm_set_consecutive_pindirs(pio, sm, data->SCLK_PIN, 1, true);
    pio_sm_set_consecutive_pindirs(pio, sm, data->D_C_PIN, 1, true);

    sm_config_set_out_pins(&c, data->MOSI_PIN, 1);
    sm_config_set_set_pins(&c, data->D_C_PIN, 1);
    sm_config_set_sideset_pins(&c, data->SCLK_PIN);

    sm_config_set_out_shift(&c, false, true, 16);
    sm_config_set_clkdiv(&c, clk_div);

    pio_sm_init(pio, sm, offset, &c);
    pio_sm_set_enabled(pio, sm, true);

}

void init_dma(){
    dma_channel_Display = dma_claim_unused_channel(true);
    dma_channel_config dma_config = dma_channel_get_default_config(dma_channel_Display);

    channel_config_set_transfer_data_size(&dma_config, DMA_SIZE_16);
    channel_config_set_read_increment(&dma_config, true);
    channel_config_set_write_increment(&dma_config, false);
    channel_config_set_dreq(&dma_config, pio_get_dreq(pio, sm, true));

    dma_channel_configure(dma_channel_Display, &dma_config, &pio->txf[sm], NULL, 0, false);
}

void select_screen(uint8_t ScreenId){
    gpio_put(Displays->display[ScreenId].SS_PIN, 0);
}

void deselect_all_screens(){
    for (int i = 0; i < Screen_Count; i++){
        gpio_put(Displays->display[i].SS_PIN, 1);
    }
}

// Let op is een Blocking functie!!
// Dus niet in interupt aanroepen!!
void screens_reset(){
    gpio_put(Displays->Reset_PIN, 0);
    sleep_ms(10);
    gpio_put(Displays->Reset_PIN, 1);
    sleep_ms(10);
}

void init_dma_buffer(CommandCovert Buffer[6]){
    Buffer[0].Struct.Data = 0x21;
    Buffer[0].Struct.Type = DC_COMMAND;

    Buffer[1].Struct.Data = 0x00;
    Buffer[1].Struct.Type = DC_COMMAND;

    Buffer[2].Struct.Data = SSD1306_WIDTH - 1;
    Buffer[2].Struct.Type = DC_COMMAND;

    Buffer[3].Struct.Data = 0x22;
    Buffer[3].Struct.Type = DC_COMMAND;

    Buffer[4].Struct.Data = 0x00;
    Buffer[4].Struct.Type = DC_COMMAND;

    Buffer[5].Struct.Data = (SSD1306_HEIGHT / 8) - 1;
    Buffer[5].Struct.Type = DC_COMMAND;
}

void ssd1306_Screens_init(ssd1306_displays *data){
    Displays = data;
    init_pio(data);
    init_dma();

    // Configure Reset pin
    gpio_init(data->Reset_PIN);
    gpio_set_dir(data->Reset_PIN, GPIO_OUT);
    gpio_put(data->Reset_PIN, 1);

    screens_reset();

    // Configure Slave Select pins
    for (int i = 0; i < Screen_Count; i++){
        gpio_init(data->display[i].SS_PIN);
        gpio_set_dir(data->display[i].SS_PIN, GPIO_OUT);
        gpio_put(data->display[i].SS_PIN, 1);
    }
    
    // Configure Displays
    for (int i = 0; i < Screen_Count; i++){
        select_screen(i);
        
        dma_channel_transfer_from_buffer_now(dma_channel_Display, init_sequence, sizeof(init_sequence) / sizeof(init_sequence[0]));
        dma_channel_wait_for_finish_blocking(dma_channel_Display);
        while (!pio_sm_is_tx_fifo_empty(pio, sm)) {
            tight_loop_contents();
        }
        sleep_us(10);
        
        deselect_all_screens();

        init_dma_buffer(Displays->display[i].InitSequence);

        for (int x = 0; x < SSD1306_BUF_LEN; x++){
            Displays->display[i].Buffer[x].Struct.Type = DC_DATA;
            Displays->display[i].Buffer[x].Struct.Data = 0x00;
        }
    }

    dma_busy_display=0;
    
    dma_channel_set_irq0_enabled(dma_channel_Display, true);

    hardware_alarm_claim(1);
    irq_set_exclusive_handler(TIMER_IRQ_1, timer_interupt_ssd1306_display);
    irq_set_enabled(TIMER_IRQ_1, true);

    data->dma_channel = dma_channel_Display;
}


void dma_send_non_blocking(uint8_t ScreenId){
    select_screen(ScreenId);

    dma_channel_transfer_from_buffer_now(dma_channel_Display, Displays->display[ScreenId].InitSequence, TX_TOTAL_LEN);
}

void ssd1306_Update_screen(uint8_t ScreenId){
    if (dma_busy_display == 0){
        dma_busy_display = 1;
        dma_send_non_blocking(ScreenId);
    }
    else {
        Displays->display[ScreenId].NeedsUpdate = 1;
    }
}

void timer_interupt_ssd1306_display(){
    hw_clear_bits(&timer_hw->intr, 1u << 1);

    deselect_all_screens();
    for (int i = 0; i < Screen_Count; i++){
        if(Displays->display[i].NeedsUpdate == 1){
            Displays->display[i].NeedsUpdate = 0;
            dma_send_non_blocking(i);
            return;
        }
    }
    dma_busy_display = 0;
}

void dma_interupt_ssd1306_display(){ // wait 250 us with timer intrupt to let the fifo buffer empty
    uint64_t target_time = timer_hw->timerawl + 1250;
    timer_hw->alarm[1] = (uint32_t)target_time;

    hw_set_bits(&timer_hw->inte, 1u << 1);
}
