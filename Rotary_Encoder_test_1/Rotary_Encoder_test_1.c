#include <stdio.h>
#include "pico/stdlib.h"
#include "hardware/gpio.h"

#include "Rotary_encoder.h"

void GPIO_Interupt(uint gpio, uint32_t events){
    switch (gpio) {
        case 3:
            gpio_callback_rotary_encoder(0,ENCODER_BUTTON);
            break;
        case 4:
            gpio_callback_rotary_encoder(0,ENCODER_TURN);
            break;
        case 5:
            gpio_callback_rotary_encoder(0,ENCODER_TURN);
            break;
        default:
            break;
    }
}

void EncoderCallback(EncoderEvent event, int Rotation){
    if (event == ENCODER_BUTTON_PUSH){
        printf("Knop ingedrukt.\n");
    }
    else if (event == ENCODER_BUTTON_RELEASE){
        printf("Knop losgelaten.\n");
    }
    else if (event == ENCODER_TURN_RIGHT){
        printf("Turned Left. Rotation: %d.\n",Rotation);
    }
    else if (event == ENCODER_TURN_LEFT){
        printf("Turned Right. Rotation: %d.\n",Rotation);
    }
}

int main() {
    stdio_init_all();

    RotaryEncoder Encoder = {
        .ChannelA = 4,
        .ChannelB = 5,
        .PushButton = 3,
        .LimitUP = 510,
        .LimitDOWN = 0,
        .callback = &EncoderCallback
    };

    Init_Rotary_Encoder(&Encoder);

    //set callback in main so other components can also use GPIO interupts
    gpio_set_irq_callback(&GPIO_Interupt);
    irq_set_enabled(IO_IRQ_BANK0, true);

    while (true) {
        tight_loop_contents();
    }
    return 0;
}