#include "pico/stdlib.h"
#include "hardware/gpio.h"
#include <stdio.h>

#include "Rotary_encoder.h"

volatile RotaryEncoder *Encoders[RotaryEncoderCount];

volatile int EncodersCount = 0;

uint8_t GetIntFromEncoder(bool RawA, bool RawB){
    uint8_t Decimal  = ((!RawB) << 1) | (RawB ^ RawA);
    return Decimal;
}

const int8_t RotaryEncoderLUT[7][4] = {
    {-1, 0, 1, 0}, //remeberd state -3
    { 0,-1, 0, 1}, //remeberd state -2
    { 1, 0,-1, 0}, //remeberd state -1
    { 0, 1, 0,-1}, //remeberd state 0
    {-1, 0, 1, 0}, //remeberd state 1
    { 0,-1, 0, 1}, //remeberd state 2
    { 1, 0,-1, 0}  //remeberd state 3
};

void gpio_callback_rotary_encoder(uint8_t EncoderId, EncoderEvent event) {
    RotaryEncoder *Encoder = Encoders[EncoderId];
    if(event == ENCODER_TURN){
        uint8_t RawA = gpio_get(Encoder->ChannelA);
        uint8_t RawB = gpio_get(Encoder->ChannelB);

        uint8_t Decimal = GetIntFromEncoder(RawA,RawB);

        Encoder->LastRotationValue += RotaryEncoderLUT[Encoder->LastRotationValue+3][Decimal];

        if (Encoder->LastRotationValue == 4){
            Encoder->LastRotationValue = 0;

            if (Encoder->LimitDOWN < Encoder->Rotation){
                Encoder->Rotation--;
                Encoder->callback(ENCODER_TURN_LEFT, Encoder->Rotation);
            }
        }
        else if (Encoder->LastRotationValue == -4){
            Encoder->LastRotationValue = 0;

            if (Encoder->LimitUP > Encoder->Rotation){
                Encoder->Rotation++;
                Encoder->callback(ENCODER_TURN_RIGHT, Encoder->Rotation);
            }
        }
    }
    else if(event == ENCODER_BUTTON){
        uint8_t Raw = gpio_get(Encoder->PushButton);
        if((Raw != Encoder->LastButtonState)){

            Encoder->LastButtonState = Raw;
            if(Raw == 1){
                Encoder->callback(ENCODER_BUTTON_RELEASE, Encoder->Rotation);
            }
            else {
                Encoder->callback(ENCODER_BUTTON_PUSH, Encoder->Rotation);
            }
        }
    }
}

void Init_Rotary_Encoder(RotaryEncoder *Encoder) {
    
    if(EncodersCount == RotaryEncoderCount){
        printf("Too many rotary encoder init calls enlarge Max amount.\n"
               "Last one to init will not be used now.\n");
        return;
    }
    
    Encoders[EncodersCount] = Encoder;
    EncodersCount++;

    gpio_init(Encoder->ChannelA);
    gpio_set_dir(Encoder->ChannelA, GPIO_IN);
    gpio_pull_up(Encoder->ChannelA);

    gpio_init(Encoder->ChannelB);
    gpio_set_dir(Encoder->ChannelB, GPIO_IN);
    gpio_pull_up(Encoder->ChannelB);

    gpio_init(Encoder->PushButton);
    gpio_set_dir(Encoder->PushButton, GPIO_IN);
    gpio_pull_up(Encoder->PushButton);


    Encoder->LastButtonState = 1;
    Encoder->LastRotationValue = GetIntFromEncoder(gpio_get(Encoder->ChannelA), gpio_get(Encoder->ChannelB));

    Encoder->Rotation = 0;

    gpio_set_irq_enabled(Encoder->ChannelA, GPIO_IRQ_EDGE_RISE | GPIO_IRQ_EDGE_FALL, true);
    gpio_set_irq_enabled(Encoder->ChannelB, GPIO_IRQ_EDGE_RISE | GPIO_IRQ_EDGE_FALL, true);

    gpio_set_irq_enabled(Encoder->PushButton, GPIO_IRQ_EDGE_RISE | GPIO_IRQ_EDGE_FALL, true);

    irq_set_enabled(IO_IRQ_BANK0, true);

    return;
}