#ifndef ECU_OBC_H
#define ECU_OBC_H

#include "stm32f3xx_hal.h"
#include <stdint.h>

extern uint16_t obc_grid_voltage;
extern uint16_t obc_ac_current;
extern uint8_t obc_plug_connected;
extern uint8_t obc_max_current;

/* Main logic function called every 5ms */
void ECU_OBC_Process(CAN_HandleTypeDef *hcan);

#endif /* ECU_OBC_H */
