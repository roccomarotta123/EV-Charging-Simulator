#ifndef ECU_THERMAL_H
#define ECU_THERMAL_H

#include "stm32f3xx_hal.h"
#include <stdint.h>

extern uint8_t thermal_coolant_temp;
extern uint8_t thermal_pump_rpm; // scaled by 10
extern uint8_t thermal_fans_percent;

/* Main logic function called every 100ms */
void ECU_Thermal_Process(CAN_HandleTypeDef *hcan);

#endif /* ECU_THERMAL_H */
