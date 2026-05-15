#ifndef CAN_DRIVER_H
#define CAN_DRIVER_H

#include "stm32f3xx_hal.h"

/* Initialize the CAN hardware filters and start the CAN peripheral */
void CAN_Driver_Init(CAN_HandleTypeDef *hcan);

/* Transmit a CAN frame with a standard 11-bit ID */
HAL_StatusTypeDef CAN_Transmit(CAN_HandleTypeDef *hcan, uint32_t stdId, uint8_t *data, uint8_t length);

#endif /* CAN_DRIVER_H */
