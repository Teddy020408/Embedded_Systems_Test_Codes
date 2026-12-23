#include <stdlib.h>
#include <math.h>
#include <stdio.h>

#include "hardware/dma.h"
#include "pico/stdlib.h"
#include "hardware/adc.h"
#include "hardware/irq.h"

#include "Potmeter.h"

static volatile Potentiometer *global_pot;
volatile int dma_channel_potmeter;

void Pot_Dma_Irq(void) {    

    adc_run(false);
    adc_fifo_drain();

    Potentiometer *pot = global_pot;

    int sum = 0;
    for(int i = 0; i < FILTER_SIZE; i++){
        sum += pot->buffer[i];
    }

    uint16_t current_avg = sum >> FILTER_SHIFT;


    if (current_avg + END_DEAD_ZONE < pot->min_raw) pot->min_raw = current_avg + END_DEAD_ZONE;
    if (current_avg - END_DEAD_ZONE > pot->max_raw) pot->max_raw = current_avg - END_DEAD_ZONE;

    if (abs((int)current_avg - (int)pot->last_stable_raw) > MIN_STEPS_CHANGE) {
        pot->last_stable_raw = current_avg;

        uint16_t range;
        if (pot->max_raw > pot->min_raw){
            range = pot->max_raw - pot->min_raw;
        }
        else range = 1;

        uint raw_full_range;

        raw_full_range = (current_avg - pot->min_raw) *  4095 / range;

        if (raw_full_range > 5000){
            raw_full_range = 0;
        }

        if (pot->on_change != NULL) {
            pot->on_change(raw_full_range);
        }
    }
    
    dma_channel_set_write_addr(dma_channel_potmeter, pot->buffer, true);
    adc_run(true);

}


void pot_set_callback(pot_change_callback_t callback) {
    global_pot->on_change = callback;
}

void pot_init(Potentiometer *pot) {
    global_pot = pot;

    adc_init();
    adc_gpio_init(pot->gpio_pin);
    adc_select_input(pot->adc_channel);

    pot->last_stable_raw = 100;

    pot->min_raw = 50;
    pot->max_raw = 4040;

    
    adc_fifo_setup(true, true, 1, false, false);
    adc_set_clkdiv(46000.0f);
    
    dma_channel_potmeter = dma_claim_unused_channel(true);
    dma_channel_config dma_config = dma_channel_get_default_config(dma_channel_potmeter);

    channel_config_set_transfer_data_size(&dma_config, DMA_SIZE_16);
    channel_config_set_read_increment(&dma_config, false);
    channel_config_set_write_increment(&dma_config, true);
    channel_config_set_dreq(&dma_config, DREQ_ADC);

    dma_channel_set_irq0_enabled(dma_channel_potmeter, true);

    dma_channel_configure(dma_channel_potmeter, &dma_config, pot->buffer, &adc_hw->fifo, FILTER_SIZE, true);

    pot->dma_channel_pot = dma_channel_potmeter;

    adc_run(true);
}
