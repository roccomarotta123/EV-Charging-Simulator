# ⚡ EV Charging & BMS Simulator

![STM32](https://img.shields.io/badge/Hardware-STM32F3Discovery-blue.svg)
![RTOS](https://img.shields.io/badge/OS-FreeRTOS-green.svg)
![Protocol](https://img.shields.io/badge/Protocol-CAN%20%7C%20UDS-orange.svg)

**EV Charging Simulator** is an embedded software project that simulates a complete Electric Vehicle charging network on a single microcontroller. It is designed to showcase automotive software architecture, real-time operating systems (RTOS), and industry-standard diagnostic protocols.

This project was built to demonstrate proficiency in embedded systems and automotive protocols, specifically targeting Service Engineering and Diagnostics domains (like those at Tesla).

---

## 🚗 Project Overview

Modern Electric Vehicles rely on complex networks of Electronic Control Units (ECUs) to manage charging and battery health. This project simulates three critical ECUs communicating over a Controller Area Network (CAN):

1. **BMS (Battery Management System):** Monitors State of Charge (SoC), pack voltage, and cell temperatures. Controls the high-voltage contactors.
2. **OBC (On-Board Charger):** Simulates the connection to the AC grid, handling plug state and AC current limits.
3. **Thermal Management ECU:** Controls the cooling pump and fans based on the battery's thermal state.

All ECUs run as independent, concurrent tasks managed by **FreeRTOS**, exchanging data via CAN loopback and OS Queues.

---

## ✨ Key Features

- **Real-Time Simulation:** Independent RTOS tasks simulate the physical behavior of charging (e.g., SoC curves, temperature rise, contactor delays).
- **CAN Bus Communication:** ECUs broadcast periodic status frames (10ms to 100ms) over a simulated CAN bus (500 kbit/s).
- **Automotive Diagnostics (UDS - ISO 14229):** Implements an event-driven UDS server capable of:
  - Reading vehicle data (`ReadDataByIdentifier` - `0x22`) like VIN, SoC, and Temperatures.
  - Diagnostic Session Control (`0x10`).
  - ECU Hard Reset (`0x11`).
- **Live Debug Dashboard:** A low-priority task aggregates the system state and streams a live, formatted dashboard via UART.

---

## 🛠️ Hardware Requirements

- **Board:** STM32F3DISCOVERY (STM32F303VCT6)
- **Debugger:** On-board ST-LINK
- **Serial Output:** USB-to-TTL Serial Adapter connected to `PA2` (TX) and `PA3` (RX) at 115200 baud.

---

## 🚀 How It Works (The Simulation Flow)

When the system boots:
1. The **OBC** waits 5 seconds and simulates a plug-in event.
2. The **BMS** receives the plug state via CAN, closes the High-Voltage contactors, and begins ramping up the battery voltage and SoC.
3. As the battery charges, the cell temperature rises. Once it hits a critical threshold (35°C), the **Thermal ECU** detects this via CAN and activates the cooling water pump.
4. Throughout the process, an external tester can send **UDS requests** to read the VIN or trigger an ECU reset.

### 🖥️ Serial Dashboard Output
Connecting a serial terminal to the board outputs a real-time view of the entire vehicle network:

```text
# =================== EV CHARGING SIMULATOR ===================
[BMS   ] SoC: 45% | Pack: 375V | Curr: 32A | Contactor: CLOSED
[OBC   ] Grid: 232V AC | Plug: CONNECTED | Max Current: 32A
[THERM ] Coolant: 35C | Pump: 2000 RPM | Fans: 30%
[DTC   ] Active: 0 | Stored: NONE
```

### 🚥 On-Board LED Indicators
- **PE11 (Green):** RTOS Heartbeat (Toggles every 200ms)
- **PE8 (Blue):** OBC Cable Connected
- **PE9 (Red):** Thermal Alarm (Cell Temp > 50°C)
- **PE10 (Orange):** Active Diagnostic Trouble Code (DTC)

---

## 🏗️ Software Architecture Highlights

- **Interrupt-Driven RX:** CAN messages are received via hardware interrupts (ISR), keeping CPU usage low.
- **Thread Safety:** ISRs offload payload parsing to a FreeRTOS Queue, unblocking a high-priority Router task via Semaphores. UART printing is protected by Mutexes.
- **Scaling Factors:** Simulates physical values (like RPMs) using automotive scaling factors in standard `uint8_t` frames to optimize bus bandwidth.

---
*Developed as a technical showcase for Automotive Software Engineering.*
