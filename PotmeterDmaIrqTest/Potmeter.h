#ifndef _H_POTMETER_

#define _H_POTMETER_

#include <stdint.h>

#define FILTER_SIZE         16 // has to be an 2^x value: 2, 4, 8, 16, 32 etc..
#define MIN_STEPS_CHANGE    15

#define FILTER_SHIFT        __builtin_ctz(FILTER_SIZE) // counts how many zeros there are before an 1 from LSB to MSB
#define FILTER_MASK         (FILTER_SIZE - 1)

#define END_DEAD_ZONE 10

typedef void (*pot_change_callback_t)(
    uint16_t                raw
);

typedef struct {
    uint8_t                 gpio_pin            ;
    uint8_t                 adc_channel         ;
    
    uint16_t                buffer[FILTER_SIZE] ;
    uint16_t                last_stable_raw     ;
    
    uint16_t                min_raw             ;
    uint16_t                max_raw             ;

    pot_change_callback_t   on_change           ;

    int                     dma_channel_pot     ;
}   Potentiometer;

void    pot_set_callback    (pot_change_callback_t callback );
void    pot_init            (Potentiometer *pot                                 );
void    Pot_Dma_Irq         (void                                               );

#endif