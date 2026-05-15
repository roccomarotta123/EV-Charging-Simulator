#include "uds.h"
#include "can_driver.h"
#include "ecu_bms.h"
#include <string.h>

/* ISO 15765-2 Single Frame handler for UDS */
void UDS_ProcessFrame(CAN_HandleTypeDef *hcan, uint8_t *data, uint8_t length) {
    if (length == 0) return;

    uint8_t pci = data[0] >> 4;
    uint8_t sf_dl = data[0] & 0x0F;

    // Only handling Single Frames (PCI = 0)
    if (pci != 0 || sf_dl == 0 || sf_dl > 7) {
        return; 
    }

    uint8_t service_id = data[1];
    uint8_t resp_data[8] = {0};
    uint8_t resp_len = 0;

    switch (service_id) {
        case 0x10: // Diagnostic Session Control
            if (sf_dl >= 2) {
                // Accept any session and send positive response
                resp_data[1] = 0x50; // service_id + 0x40
                resp_data[2] = data[2]; // echo sub-function
                resp_len = 3;
            }
            break;

        case 0x22: // Read Data By Identifier
            if (sf_dl >= 3) {
                uint16_t did = (data[2] << 8) | data[3];
                resp_data[1] = 0x62; // service_id + 0x40
                resp_data[2] = data[2];
                resp_data[3] = data[3];
                
                if (did == 0x0100) { // BMS SoC
                    resp_data[4] = bms_soc;
                    resp_len = 5;
                } else if (did == 0x0101) { // Max Cell Temp
                    resp_data[4] = bms_max_cell_temp;
                    resp_len = 5;
                } else {
                    // NRC 31: Request Out Of Range
                    resp_data[1] = 0x7F;
                    resp_data[2] = service_id;
                    resp_data[3] = 0x31;
                    resp_len = 4;
                }
            }
            break;

        case 0x11: // ECU Reset
            if (sf_dl >= 2 && data[2] == 0x01) { // Hard reset
                resp_data[1] = 0x51;
                resp_data[2] = 0x01;
                resp_len = 3;
                
                // Send response before resetting
                resp_data[0] = resp_len - 1; 
                CAN_Transmit(hcan, UDS_RESP_ID, resp_data, 8);
                
                HAL_Delay(50); // give time to transmit
                NVIC_SystemReset();
            }
            break;

        default:
            // NRC 11: Service Not Supported
            resp_data[1] = 0x7F;
            resp_data[2] = service_id;
            resp_data[3] = 0x11;
            resp_len = 4;
            break;
    }

    if (resp_len > 0) {
        resp_data[0] = resp_len - 1; // PCI for Single Frame with length
        
        // Pad the rest with 0x55 or 0xAA (typical CAN padding)
        for(uint8_t i = resp_len; i < 8; i++) {
            resp_data[i] = 0xAA;
        }

        CAN_Transmit(hcan, UDS_RESP_ID, resp_data, 8);
    }
}
