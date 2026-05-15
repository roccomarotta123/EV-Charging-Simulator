# SPECIFICHE PROGETTO — EV CHARGING & BMS SIMULATOR SU STM32F3DISCOVERY

## TITOLO

Simulatore di rete ECU Charging (BMS, OBC, Thermal) con protocollo CAN e diagnostica UDS
su STM32F3Discovery usando FreeRTOS e HAL.

## OBIETTIVO

Simulare la rete di centraline di ricarica di un veicolo elettrico (EV)
comunicanti tramite bus CAN in modalità loopback, con supporto al
protocollo diagnostico UDS (ISO 14229) per l'analisi di dati e guasti (DTC).

## HARDWARE UTILIZZATO

- Scheda: STM32F3Discovery (MCU: STM32F303VCT6)
- Periferica CAN in modalità Loopback (nessun componente esterno)
- USART2 per output di debug su PC a 115200 baud
- 4 LED integrati: PE11 verde, PE10 arancione, PE9 rosso, PE8 blu

## ARCHITETTURA SOFTWARE

Sistema operativo: FreeRTOS (CMSIS V2) con HAL STM32

Task previsti (in CubeMX configurare solo Name, Priority, Stack Size e Entry Function):

- ECU_BMS_Task       : priorità Normal,      stack 128 words, Entry Function: Start_ECU_BMS_Task
- ECU_OBC_Task       : priorità AboveNormal, stack 128 words, Entry Function: Start_ECU_OBC_Task
- ECU_Thermal_Task   : priorità Normal,      stack 128 words, Entry Function: Start_ECU_Thermal_Task
- UDS_Diagnostic_Task: priorità High,        stack 256 words, Entry Function: Start_UDS_Diagnostic_Task
- Debug_UART_Task    : priorità Low,         stack 256 words, Entry Function: Start_Debug_UART_Task

*(Nota: il "periodo" dei task verrà implementato via software nei file .c tramite la funzione `osDelay()`)*

Oggetti FreeRTOS:

- 1 Queue (profondità 16) per smistamento frame CAN in ricezione
- 1 Binary Semaphore rilasciato dall’ISR CAN alla ricezione
- 1 Mutex per accesso condiviso alla UART

## CONFIGURAZIONE CAN

- Periferica: CAN
- Modalità: Loopback
- Baudrate: 500 kbit/s (Parametri timing calcolati tramite CubeMX in base al clock APB1)
- ID standard a 11 bit
- Filtri hardware configurati per smistamento per range di ID su FIFO0

## MAPPA ID CAN — FRAME PERIODICI

0x100  BMS      SoC% (1 byte), Voltaggio Pack (2 byte), Corrente Pack (2 byte)   10ms
0x101  BMS      Stato Contattori (1B), Temp Max Cella (1B), Flag Guasto (1B)     100ms
0x200  OBC      Tensione Rete AC (2 byte), Corrente AC (2 byte)                  5ms
0x201  OBC      Stato Cavo Connesso (1B), Limite Corrente Colonnina (1B)         5ms
0x300  Thermal  Temp Liquido Raffreddamento (1B), RPM Pompa (1B), Ventole (1B)   100ms

## MAPPA ID CAN — DIAGNOSTICA UDS

0x7DF  Tester → ECU      Richiesta broadcast OBD-II
0x7E0  Tester → BMS      Indirizzamento fisico (Diagnostica Batteria/Ricarica)
0x7E8  BMS → Tester      Risposta positiva/negativa

## SERVIZI UDS IMPLEMENTATI (ISO 14229)

0x10  DiagnosticSessionControl
- 0x01 defaultSession
- 0x03 extendedDiagnosticSession

0x22  ReadDataByIdentifier
- DID 0xF190  VIN (17 byte, valore fisso “TESLAINTERN000001”)
- DID 0x0100  State of Charge (SoC) % (1 byte)
- DID 0x0101  Temperatura Massima Cella (1 byte)
- DID 0x0102  Limite Corrente di Ricarica (1 byte)

0x19  ReadDTCInformation (subfunction 0x02 — reportDTCByStatusMask)

0x14  ClearDiagnosticInformation

0x11  ECUReset (hardReset → NVIC_SystemReset())

0x7F  Negative Response Code per servizi non supportati

## GESTIONE DTC (DIAGNOSTIC TROUBLE CODES)

Ogni DTC ha: codice (3 byte), status byte (confirmed/pending/stored),
API set/clear/count.

Tabella DTC focalizzata sulla Ricarica:
P0A0A  HV System Isolation Fault            BMS rileva dispersione (simulata)
P0D11  Charge Port Temp Sensor Fault        Temperatura presa > 90°C
P0AA6  HV Contactor Stuck Open              I contattori BMS non si chiudono
C1E12  OBC AC Input Overvoltage             Tensione AC > 250V
B1234  Thermal Pump Malfunction             RPM Pompa = 0 durante la carica rapida

## LOGICA DI SIMULAZIONE

BMS (Battery Management System):

- SoC sale da 20% a 80% lentamente.
- Voltaggio pack sale proporzionalmente (es. 350V -> 400V).
- Corrente di carica impostata dall'OBC.
- DTC P0A0A generato casualmente o simulabile tramite comando UART.
- Contattori chiusi quando il cavo è connesso.

OBC (On-Board Charger):

- Rileva inserimento cavo (variabile simulata che passa a 1).
- Tensione di rete nominale a 230V (oscilla leggermente). Se supera 250V -> DTC C1E12.
- Richiede la chiusura dei contattori al BMS.

Thermal Management:

- Temperatura sale durante la carica.
- Se la temperatura cella > 40°C, la pompa aumenta gli RPM.
- Se RPM Pompa == 0 mentre OBC eroga corrente, si genera il DTC B1234.

## OUTPUT UART (ogni 200ms)

# =================== EV CHARGING SIMULATOR ===================
[BMS   ] SoC: 45% | Pack: 375V | Curr: 32A | Contactor: CLOSED
[OBC   ] Grid: 232V AC | Plug: CONNECTED | Max Current: 32A
[THERM ] Coolant: 35C | Pump: 2000 RPM | Fans: 30%
[DTC   ] Active: 0 | Stored: 1 (P0AA6)

## COMPORTAMENTO LED

PE11  Verde    Lampeggio ogni 500ms (heartbeat sistema)
PE10  Arancio  Acceso se almeno un DTC è attivo
PE9   Rosso    Acceso se Temperatura Cella > 50°C (Allarme Termico)
PE8   Blu      Acceso se Cavo di Ricarica Connesso (OBC State)

## VINCOLI IMPLEMENTATIVI

- Compilatore: arm-none-eabi-gcc con ottimizzazione -O2
- Solo driver HAL (no LL)
- Nessuna allocazione dinamica (no malloc/free)
- Oggetti FreeRTOS statici (cb_mem/cb_size)
- TX CAN con retry se mailbox piena
- RX CAN: ISR rilascia semaforo, task router smista per range ID
- UDS: solo Single Frame ISO 15765-2 (DLC <= 7)

## FILE SORGENTE RICHIESTI

Core/Src/main.c
Core/Src/freertos.c
Core/Src/can_driver.c      Core/Inc/can_driver.h
Core/Src/uds.c             Core/Inc/uds.h
Core/Src/ecu_bms.c         Core/Inc/ecu_bms.h
Core/Src/ecu_obc.c         Core/Inc/ecu_obc.h
Core/Src/ecu_thermal.c     Core/Inc/ecu_thermal.h
README.md
cubemx_config.md
