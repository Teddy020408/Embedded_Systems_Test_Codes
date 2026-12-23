#include "hardware/pio.h"
#include <stdlib.h>
#include "pico/stdlib.h"
#include "hardware/clocks.h"
#include "stdio.h"

#include "WS2812.h"


int main() {
    stdio_init_all();

    //stdio_uart_init_full(uart1, 115200, 5, 4);

    #define STRIP_0_LEDS 1

    WS2812_Ledstrips system_data;
    system_data.pio = pio0;
    system_data.statemachine = 0;

    system_data.strips[0].gpio = 13;
    system_data.strips[0].Led_Count = STRIP_0_LEDS;

    WS2812_Ledstrips_Init(&system_data);

    uint8_t step = 0;

    while (true) {
        for (int i = 0; i < STRIP_0_LEDS; i++) {
            if (step % 3 == 0)      system_data.strips[0].Buffer[i] = (PixelColor){ .r = 20, .g = 0,  .b = 0  };
            else if (step % 3 == 1) system_data.strips[0].Buffer[i] = (PixelColor){ .r = 0,  .g = 0, .b = 20  };
            else                    system_data.strips[0].Buffer[i] = (PixelColor){ .r = 0,  .g = 20,  .b = 0 };
        }


        update_strip(0);

        step++;
       
        uint32_t freq = clock_get_hz(clk_sys);
        printf("Current system clock speed: %u Hz (%u MHz)\n", freq, freq / 1000000);

        sleep_ms(1000);
    }
    return 0;
}