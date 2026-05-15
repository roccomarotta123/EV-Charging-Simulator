#include "ecu_bms.h"
#include "can_driver.h"
#include "ecu_obc.h" // For OBC state interactions

uint8_t bms_soc = 20; // Starts at 20%
uint16_t bms_pack_voltage = 350; // 350V
uint16_t bms_pack_current = 0;
uint8_t bms_contactor_state = 0; // 0: Open, 1: Closed
uint8_t bms_max_cell_temp = 25; // 25C
uint8_t bms_fault_flag = 0;

static uint32_t bms_tick_counter = 0;

void ECU_BMS_Process(CAN_HandleTypeDef *hcan) {
    bms_tick_counter++;

    /* Simulate Charging Logic */
    if (bms_contactor_state == 1 && obc_plug_connected == 1 && bms_fault_flag == 0) {
        bms_pack_current = obc_max_current; // Take all available current
        
        // Increase SOC very slowly
        if (bms_tick_counter % 500 == 0) { // Every 5 seconds
            if (bms_soc < 100) bms_soc++;
        }
        
        // Voltage scales with SOC roughly (350V at 20%, 400V at 100%)
        bms_pack_voltage = 350 + ((bms_soc - 20) * 50) / 80;
        
        // Temperature increases slowly
        if (bms_tick_counter % 200 == 0) {
            if (bms_max_cell_temp < 45) bms_max_cell_temp++;
        }
    } else {
        bms_pack_current = 0;
        if (bms_tick_counter % 300 == 0) {
            if (bms_max_cell_temp > 25) bms_max_cell_temp--;
        }
    }

    /* Periodically send CAN frames */
    // 0x100 sent every 10ms (every call)
    uint8_t data100[5] = {bms_soc, (bms_pack_voltage >> 8), (bms_pack_voltage & 0xFF), (bms_pack_current >> 8), (bms_pack_current & 0xFF)};
    CAN_Transmit(hcan, 0x100, data100, 5);

    // 0x101 sent every 100ms (every 10 calls)
    if (bms_tick_counter % 10 == 0) {
        uint8_t data101[3] = {bms_contactor_state, bms_max_cell_temp, bms_fault_flag};
        CAN_Transmit(hcan, 0x101, data101, 3);
    }
}
