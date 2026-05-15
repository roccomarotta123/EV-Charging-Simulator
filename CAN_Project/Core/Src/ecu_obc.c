#include "ecu_obc.h"
#include "can_driver.h"
#include "ecu_bms.h"
#include <stdlib.h>

uint16_t obc_grid_voltage = 230; // 230V AC
uint16_t obc_ac_current = 0;
uint8_t obc_plug_connected = 0;
uint8_t obc_max_current = 32; // 32A

static uint32_t obc_tick_counter = 0;

void ECU_OBC_Process(CAN_HandleTypeDef *hcan) {
    obc_tick_counter++;

    /* Simulate User Plugging in after 5 seconds */
    if (obc_tick_counter == 1000) { // 5000ms / 5ms = 1000
        obc_plug_connected = 1;
        bms_contactor_state = 1; // Request BMS to close contactors
    }

    if (obc_plug_connected) {
        obc_ac_current = bms_pack_current; // simplified, ignoring power factor
        
        // Add some noise to grid voltage
        if (obc_tick_counter % 20 == 0) {
            obc_grid_voltage = 228 + (rand() % 5);
        }
    }

    /* Send CAN frames */
    uint8_t data200[4] = {(obc_grid_voltage >> 8), (obc_grid_voltage & 0xFF), (obc_ac_current >> 8), (obc_ac_current & 0xFF)};
    CAN_Transmit(hcan, 0x200, data200, 4);

    uint8_t data201[2] = {obc_plug_connected, obc_max_current};
    CAN_Transmit(hcan, 0x201, data201, 2);
}
