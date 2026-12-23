#include <stdio.h>
#include <stdlib.h>
#include <math.h>

#include "hardware/dma.h"
#include "pico/stdlib.h"
#include "Potmeter.h"
#include "LookupTable.h"


int Pot_Dma_Channel;

void pot_interrupt_callback(uint16_t raw) {

    int percentage = round((raw / 4095.0) * 100);

    uint16_t LogPercentage = GetLogPercentage(raw);

    printf("Percentage : %3d%%.Raw : %4d. LogPercentage : %d\n",percentage, raw, LogPercentage);

}

void dma_irq_handler(void){
    uint32_t status = dma_hw->ints0;

    // deze if statement herhalen voor elke DMA channel die op deze interupt zit.
    // Het nummer  waar je mee bitshift is het kanaal die je controleert.
    if (status & (1u << Pot_Dma_Channel)) {
        dma_hw->ints0 = (1u << Pot_Dma_Channel);     
        Pot_Dma_Irq();
    }
}


int main() {
    stdio_init_all();

    Potentiometer PotMeter = {
        .gpio_pin = 26,
        .adc_channel = 0,
        .on_change = NULL
    };

    pot_init(&PotMeter);
    Pot_Dma_Channel = PotMeter.dma_channel_pot;

    pot_set_callback(pot_interrupt_callback);

    irq_set_exclusive_handler(DMA_IRQ_0, dma_irq_handler);
    irq_set_enabled(DMA_IRQ_0, true);


    while (true) {
        tight_loop_contents();
    }

    return 0;
}
