#include <stdio.h>
#include "pico/stdlib.h"
#include "hardware/pio.h"
#include "hardware/clocks.h"
#include "hardware/irq.h"

#include "InfraRood.pio.h"
#include "InfraRood.h"

volatile Ir_sensor *InfraRood_Sensor;

void Pio_Interupt_Handler(){
    if (pio_interrupt_get(InfraRood_Sensor->pio, InfraRood_Sensor->statemachine)) {
        if (!pio_sm_is_rx_fifo_empty(InfraRood_Sensor->pio, InfraRood_Sensor->statemachine)){
            uint32_t ir_data = pio_sm_get(InfraRood_Sensor->pio, InfraRood_Sensor->statemachine);

            uint8_t *Data = (uint8_t *)&ir_data + 2;
            uint16_t *SenderId = (uint16_t *)&ir_data;

            if (SenderId[0]!= 0x0707){
                // Sender Id does not match with used remote so returning
                return;
            }
            if ((uint8_t)~Data[0] != Data[1]){
                // Invert data is not equal to data so data is not correct
                return;
            }

            for (int i = 0; i < InfraRood_Sensor->Commands_Set; i++){
                if (InfraRood_Sensor->Commands[i].Command == Data[1]){
                    InfraRood_Sensor->Commands[i].Callback();
                }
            }
        }

        pio_interrupt_clear(InfraRood_Sensor->pio, InfraRood_Sensor->statemachine);
    }
}

void Set_IR_Command(uint8_t Command, Command_Callback Callback){
    if (InfraRood_Sensor->Commands_Set >= Max_IR_Commands){
        printf("No more space for command enhigher value in InfraRood.h\nContuniung without this command.\n");
        return;
    }
    
    InfraRood_Sensor->Commands[InfraRood_Sensor->Commands_Set].Command = Command;
    InfraRood_Sensor->Commands[InfraRood_Sensor->Commands_Set].Callback = Callback;
    InfraRood_Sensor->Commands_Set++;
}

void InfraRood_sensor_init(Ir_sensor *Sensor) {
    InfraRood_Sensor = Sensor;

    Sensor->Commands_Set = 0;

    uint offset = pio_add_program(Sensor->pio, &InfraRood_program);

    pio_gpio_init(Sensor->pio, Sensor->pin);
    pio_sm_set_consecutive_pindirs(Sensor->pio, Sensor->statemachine, Sensor->pin, 1, false);

    gpio_pull_up(Sensor->pin);

    pio_sm_config c = InfraRood_program_get_default_config(offset);

    sm_config_set_in_shift(&c, true, true, 32);

    // Bijde Fifo buffers combineren(tx en rx)
    // Zo passen er 2 commandos
    sm_config_set_fifo_join(&c, PIO_FIFO_JOIN_RX);

    sm_config_set_in_pins(&c, Sensor->pin);
    sm_config_set_jmp_pin(&c, Sensor->pin);


    // Clock snelheid is op het tempo dat het NEC protocol gebruikt
    // Alleen heb je 10x zoveel cycles
    float div = (float)clock_get_hz(clk_sys) / (10.0f / 562.5e-6f);
    sm_config_set_clkdiv(&c, div);

    irq_set_exclusive_handler(PIO0_IRQ_0, Pio_Interupt_Handler);
    irq_set_enabled(PIO0_IRQ_0, true);

    pio_set_irqn_source_enabled(pio0, 0, pis_interrupt2, true);

    pio_sm_init(Sensor->pio, Sensor->statemachine, offset, &c);
    pio_sm_set_enabled(Sensor->pio, Sensor->statemachine, true);
}
