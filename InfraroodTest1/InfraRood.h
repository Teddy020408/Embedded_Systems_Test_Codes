#ifndef _InfraRood_H_
#define _InfraRood_H_

#include <stdint.h>

#define Max_IR_Commands 10

typedef void (* Command_Callback)(void);

typedef struct{
    uint8_t Command;
    Command_Callback Callback;
} Ir_command;

typedef struct{
    uint8_t pin;
    uint8_t Commands_Set;
    Ir_command Commands[Max_IR_Commands];
    PIO pio;
    uint statemachine;
} Ir_sensor;


void Set_IR_Command(uint8_t Command, Command_Callback Callback);
void InfraRood_sensor_init(Ir_sensor *Sensor);

#endif