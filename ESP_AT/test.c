#include "ESP.h"
#include "hardware/uart.h"
#include <stdio.h>

volatile ESP esp;

volatile int channel = 0;
volatile int volume = 0;

void set_kanaal(int n){
    printf("Kanaal is naar %d gezet.\n", n);
    channel = n;
}
void set_volume(int n){
    printf("Volume is naar %d gezet.\n", n);
    volume = n;
}


int main(){
    stdio_uart_init_full(uart0, 115200, 0, 1);


    esp.uart = uart1;
    esp.tx_pin = 8;
    esp.rx_pin = 9;

    printf("test");

    esp_init();


    while(true){
        //printf("Ip adress is :%s\n", esp.ip);
        //sleep_ms(300);
        tight_loop_contents();
    }   
}