#include <stdio.h>
#include "pico/stdlib.h"
#include "hardware/pio.h"
#include "hardware/dma.h"
#include "hardware/clocks.h"
#include <stdlib.h>
#include "ws2812.pio.h"

#include "WS2812.h"

volatile int dma_channel_WS2812;
volatile WS2812_Ledstrips *led_controller;
volatile uint8_t dma_busy_ws2812 = 0;
volatile int current_strip_id = -1;


void WS2812_Ledstrips_Init(WS2812_Ledstrips *Data){
    Data->offset = pio_add_program(Data->pio, &ws2812_program); // Programma in PIO zetten

    led_controller = Data;

    float div = clock_get_hz(clk_sys) / (8000000); // Doel snelheid is 8 Mhz dus elke 0,125 us een clockcyles

    for (int i = 0; i < LedStripCount; i++){
        ledstrip *strip = &Data->strips[i];

        strip->Buffer = calloc(sizeof(PixelColor), strip->Led_Count);
        
        // Gpio pin instellen voor de pio
        pio_gpio_init(Data->pio, strip->gpio); // this line holds the program up on the second loop iteration
        pio_sm_set_consecutive_pindirs(Data->pio, Data->statemachine, strip->gpio, 1, true);


        // Config instellen die nodig is voor deze ledstrip.
        // Deze wordt elke keer opnieuw ingesteld omdat er meerdere ledstrips werken die allemaal een andere pin nodig hebben die in de config staat
        strip->StateMachineConfig = ws2812_program_get_default_config(Data->offset);
        sm_config_set_sideset_pins(&strip->StateMachineConfig, strip->gpio);
        sm_config_set_out_shift(&strip->StateMachineConfig, false, true, BITS_PER_LED);
        sm_config_set_clkdiv(&strip->StateMachineConfig, div);

        strip->Needs_Update = 0;

    }

    dma_channel_WS2812 = dma_claim_unused_channel(true);

    dma_channel_config c = dma_channel_get_default_config(dma_channel_WS2812);
    channel_config_set_transfer_data_size(&c, DMA_SIZE_32);
    channel_config_set_read_increment(&c, true);
    channel_config_set_write_increment(&c, false);                                  
    channel_config_set_dreq(&c, pio_get_dreq(Data->pio, Data->statemachine, true));

    dma_channel_configure(
        dma_channel_WS2812,
        &c,
        &Data->pio->txf[Data->statemachine],
        NULL,
        0,
        false
    );

    dma_channel_set_irq1_enabled(dma_channel_WS2812, true);
    irq_set_exclusive_handler(DMA_IRQ_1, dma_irq_handler_WS2812);
    irq_set_enabled(DMA_IRQ_1, true);

    hardware_alarm_claim(0);
    irq_set_exclusive_handler(TIMER_IRQ_0, timer_irq_handler);
    irq_set_enabled(TIMER_IRQ_0, true);
}


void timer_irq_handler(void){ // if other stirps wanted update while it was busy make them update
    hw_clear_bits(&timer_hw->intr, 1u << 0);
    
    for (int i = 0; i < LedStripCount; i++){
        if(led_controller->strips[i].Needs_Update == 1){
            led_controller->strips[i].Needs_Update = 0;
            Start_dma_transfer(i);
            return;
        }
    }
    dma_busy_ws2812 = 0;
}

void dma_irq_handler_WS2812(void){ // wait 250 us with timer intrupt to let the fifo buffer empty
    dma_hw->ints1 = (1u << dma_channel_WS2812);

    uint64_t target_time = timer_hw->timerawl + 250;
    timer_hw->alarm[0] = (uint32_t)target_time;

    hw_set_bits(&timer_hw->inte, 1u << 0);
}



void Start_dma_transfer(uint8_t LedStripId){
    current_strip_id = LedStripId;

    ledstrip *strip = &led_controller->strips[LedStripId];
    strip->Needs_Update = 0;

    pio_sm_set_enabled(led_controller->pio, led_controller->statemachine, false);
    pio_sm_init(led_controller->pio, led_controller->statemachine, led_controller->offset, &strip->StateMachineConfig);
    pio_sm_set_enabled(led_controller->pio, led_controller->statemachine, true);

    dma_channel_transfer_from_buffer_now(
        dma_channel_WS2812,
        strip->Buffer,
        strip->Led_Count
    );
}


void update_strip(uint8_t LedStripId){ // update but when DMA is already doing one than ask to get update after
    if(dma_busy_ws2812 == 0){
        dma_busy_ws2812 = 1;
        Start_dma_transfer(LedStripId);
    }
    else {
        led_controller->strips[LedStripId].Needs_Update = 1;
    }
}
