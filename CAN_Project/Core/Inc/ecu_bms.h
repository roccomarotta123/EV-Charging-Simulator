#ifndef ECU_BMS_H
#define ECU_BMS_H

#include "stm32f3xx_hal.h"
#include <stdint.h>

/* Global variables for BMS State */
extern uint8_t bms_soc;
extern uint16_t bms_pack_voltage;
extern uint16_t bms_pack_current;
extern uint8_t bms_contactor_state;
extern uint8_t bms_max_cell_temp;
extern uint8_t bms_fault_flag;

/* Main logic function called every 10ms */
void ECU_BMS_Process(CAN_HandleTypeDef *hcan);

#endif /* ECU_BMS_H */
