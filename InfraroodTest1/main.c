#include <stdio.h>
#include "pico/stdlib.h"
#include "hardware/pio.h"
#include "hardware/clocks.h"
#include "hardware/irq.h"
#include "InfraRood.h"

#include "IR_Commands.h"

#define IR_PIN 10

volatile Ir_sensor sensor;


void Callback1(void){
    printf("1\n");
}
void Callback2(void){
    printf("2\n");
}
void Callback3(void){
    printf("3\n");
}


int main() {
    stdio_init_all();
    
    sensor.pio = pio0;
    sensor.statemachine = 2;
    sensor.pin = IR_PIN;

    InfraRood_sensor_init(&sensor);

    Set_IR_Command(IR_Command_1, Callback1);
    Set_IR_Command(IR_Command_2, Callback2);
    Set_IR_Command(IR_Command_3, Callback3);

    while (true) {
        tight_loop_contents();
    }

    return 0;
}