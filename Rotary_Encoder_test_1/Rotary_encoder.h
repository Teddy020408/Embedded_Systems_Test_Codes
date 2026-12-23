#ifndef _H_ROTARY_ENCODER

#define _H_ROTARY_ENCODER

#define RotaryEncoderCount 1

#include <stdint.h>

typedef enum {
    ENCODER_TURN_RIGHT,
    ENCODER_TURN_LEFT,
    ENCODER_TURN,
    ENCODER_BUTTON_PUSH,
    ENCODER_BUTTON_RELEASE,
    ENCODER_BUTTON
} EncoderEvent;

typedef void (*RotaryEncoderCallback)(EncoderEvent event, int Rotation);

typedef struct{
    uint8_t                 ChannelA            ;
    uint8_t                 ChannelB            ;
    uint8_t                 PushButton          ;

    int8_t                  LastRotationValue   ;
    uint8_t                 LastButtonState     ;

    int                     LimitUP             ;
    int                     LimitDOWN           ;
    int                     Rotation            ;

    RotaryEncoderCallback   callback            ;
} RotaryEncoder;

void Init_Rotary_Encoder            (RotaryEncoder *    Encoder     );

void gpio_callback_rotary_encoder   (uint8_t            EncoderId   
                                    ,EncoderEvent       event       );

#endif