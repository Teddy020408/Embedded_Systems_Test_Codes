#include "LookupTable.h"

uint16_t GetLogPercentage(uint16_t raw){
    for (int i = 0; i < 100; i++){
        if (raw < pot_log_LookupTable[i]){
            return i - 1;
        }
    }
    return 100;
}