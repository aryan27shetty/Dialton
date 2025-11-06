#pragma once

// ========= Serial =========
#define SERIAL_BAUD           115200

// ========= Radio (SX1262) =========
// Frequency in MHz
#define RF_FREQUENCY_MHZ      433.0
// LoRa params
#define LORA_BW_KHZ           125      // 125, 250, 500
#define LORA_SF               7        // 6..12
#define LORA_CR               5        
#define LORA_TX_POWER_DBM     14       
#define LORA_SYNC_WORD        0x12     // 0x34 (private)  0x12 (public)

// ========= Link Health thresholds =========
#define JITTER_WARN_MS        50
#define JITTER_BAD_MS         150
#define CRC_FAIL_WARN_PCT     10
#define CRC_FAIL_BAD_PCT      25
#define HEALTH_FAILOVER_MIN   50       // trigger failover if health stays below

// How many packets to include in rolling stats/averages
#define WINDOW_SIZE           50

// ========= SPIFFS CSV =========
#define CSV_FILENAME          "/rx_log.csv"

// ========= SIMULATION =========
// Packet period in ms (mean). Jitter & error rates configured in radio_hal when SIMULATE.
#define SIM_MEAN_PERIOD_MS    120
