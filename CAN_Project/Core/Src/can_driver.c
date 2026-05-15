#include "can_driver.h"
#include "cmsis_os.h"
#include <string.h>

extern osMessageQueueId_t CAN_RxQueueHandle;
extern osSemaphoreId_t CAN_RxSemHandle;

void CAN_Driver_Init(CAN_HandleTypeDef *hcan) {
    CAN_FilterTypeDef canFilterConfig;

    /* Configure a mask filter to accept all standard IDs */
    canFilterConfig.FilterBank = 0;
    canFilterConfig.FilterMode = CAN_FILTERMODE_IDMASK;
    canFilterConfig.FilterScale = CAN_FILTERSCALE_32BIT;
    canFilterConfig.FilterIdHigh = 0x0000;
    canFilterConfig.FilterIdLow = 0x0000;
    canFilterConfig.FilterMaskIdHigh = 0x0000;
    canFilterConfig.FilterMaskIdLow = 0x0000;
    canFilterConfig.FilterFIFOAssignment = CAN_RX_FIFO0;
    canFilterConfig.FilterActivation = ENABLE;
    canFilterConfig.SlaveStartFilterBank = 14;

    if (HAL_CAN_ConfigFilter(hcan, &canFilterConfig) != HAL_OK) {
        /* Filter configuration Error */
        Error_Handler();
    }

    /* Start the CAN peripheral */
    if (HAL_CAN_Start(hcan) != HAL_OK) {
        /* Start Error */
        Error_Handler();
    }

    /* Activate CAN RX notification */
    if (HAL_CAN_ActivateNotification(hcan, CAN_IT_RX_FIFO0_MSG_PENDING) != HAL_OK) {
        /* Notification Error */
        Error_Handler();
    }
}

HAL_StatusTypeDef CAN_Transmit(CAN_HandleTypeDef *hcan, uint32_t stdId, uint8_t *data, uint8_t length) {
    CAN_TxHeaderTypeDef txHeader;
    uint32_t txMailbox;

    txHeader.StdId = stdId;
    txHeader.ExtId = 0x01;
    txHeader.IDE = CAN_ID_STD;
    txHeader.RTR = CAN_RTR_DATA;
    txHeader.DLC = length;
    txHeader.TransmitGlobalTime = DISABLE;

    /* Wait if all mailboxes are full (simple retry mechanism) */
    uint32_t tickstart = HAL_GetTick();
    while (HAL_CAN_GetTxMailboxesFreeLevel(hcan) == 0) {
        if ((HAL_GetTick() - tickstart) > 10) {
            return HAL_TIMEOUT;
        }
        osDelay(1);
    }

    return HAL_CAN_AddTxMessage(hcan, &txHeader, data, &txMailbox);
}

/* Struct to hold the received frame to put in the queue */
typedef struct {
    CAN_RxHeaderTypeDef header;
    uint8_t data[8];
} CAN_RxFrame_t;

/* CAN RX FIFO 0 callback */
void HAL_CAN_RxFifo0MsgPendingCallback(CAN_HandleTypeDef *hcan) {
    CAN_RxFrame_t rxFrame;
    
    /* Get the message from hardware FIFO */
    if (HAL_CAN_GetRxMessage(hcan, CAN_RX_FIFO0, &rxFrame.header, rxFrame.data) == HAL_OK) {
        /* Send it to the FreeRTOS Queue (From ISR!) */
        osMessageQueuePut(CAN_RxQueueHandle, &rxFrame, 0, 0);
        /* Release the semaphore to wake up the UDS/Routing task */
        osSemaphoreRelease(CAN_RxSemHandle);
    }
}
