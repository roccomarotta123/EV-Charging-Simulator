#include "ecu_thermal.h"
#include "can_driver.h"
#include "ecu_bms.h"

uint8_t thermal_coolant_temp = 20;
uint8_t thermal_pump_rpm = 0; // x10, so 0 = 0 RPM
uint8_t thermal_fans_percent = 0;

void ECU_Thermal_Process(CAN_HandleTypeDef *hcan) {
    
    // Simple logic: if BMS cell temp > 35C, turn on pump
    if (bms_max_cell_temp > 35) {
        thermal_pump_rpm = 200; // 2000 RPM
        thermal_fans_percent = 50;
        
        if (thermal_coolant_temp < bms_max_cell_temp - 5) {
            thermal_coolant_temp++;
        }
    } else {
        thermal_pump_rpm = 0;
        thermal_fans_percent = 0;
        if (thermal_coolant_temp > 20) {
            thermal_coolant_temp--;
        }
    }

    uint8_t data300[3] = {thermal_coolant_temp, thermal_pump_rpm, thermal_fans_percent};
    CAN_Transmit(hcan, 0x300, data300, 3);
}
