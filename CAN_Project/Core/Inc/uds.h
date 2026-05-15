#ifndef UDS_H
#define UDS_H

#include "stm32f3xx_hal.h"
#include <stdint.h>

#define UDS_REQ_ID_PHYS 0x7E0
#define UDS_REQ_ID_BROADCAST 0x7DF
#define UDS_RESP_ID     0x7E8

/* Process an incoming UDS frame */
void UDS_ProcessFrame(CAN_HandleTypeDef *hcan, uint8_t *data, uint8_t length);

#endif /* UDS_H */
