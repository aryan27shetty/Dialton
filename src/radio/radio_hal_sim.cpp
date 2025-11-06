#include "radio_hal.h"
#include "../config_pins.h"

#ifndef SIMULATE
  #include <RadioLib.h>

  // ====== Pin mapping (adjust to your wiring) ======
  // Example for common ESP32 wiring:
  //  NSS/CS: 5,  DIO1: 26,  NRST: 27,  BUSY: 25
  static Module*   _mod = nullptr;
  static SX1262*   _radio = nullptr;

  static const int PIN_NSS  = 5;
  static const int PIN_DIO1 = 26;
  static const int PIN_NRST = 27;
  static const int PIN_BUSY = 25;
#endif

bool RadioHAL::begin() {
#ifdef SIMULATE
  _simNextDueMs = millis() + 500;
  _simId = 0;
  return true;
#else
  _mod = new Module(PIN_NSS, PIN_DIO1, PIN_NRST, PIN_BUSY, SPI, SPISettings());
  _radio = new SX1262(_mod);

  int state = _radio->begin(RF_FREQUENCY_MHZ,
                            LORA_BW_KHZ,
                            LORA_SF,
                            LORA_CR,
                            RADIOLIB_SX126X_SYNC_WORD_PRIVATE,
                            LORA_TX_POWER_DBM);
  if (state != RADIOLIB_ERR_NONE) {
    Serial.printf("[RADIO] begin() failed, code=%d\n", state);
    return false;
  }

  // Use public/private sync as desired
  _radio->setSyncWord(LORA_SYNC_WORD);

  // Enable CRC
  _radio->setCRC(true);

  // Start in receive mode
  _radio->startReceive();
  Serial.println("[RADIO] SX1262 ready (RX)");
  return true;
#endif
}

bool RadioHAL::receiveOnce(RadioPacket& out) {
#ifdef SIMULATE
  // ===== Simulation model =====
  uint32_t now = millis();
  if (now < _simNextDueMs) return false;

  // Schedule next packet with jitter around mean
  // mean = SIM_MEAN_PERIOD_MS, add +/- up to 60 ms
  int jitter = random(-60, 61);
  uint32_t period = SIM_MEAN_PERIOD_MS + (uint32_t)max(0, SIM_MEAN_PERIOD_MS + jitter);
  _simNextDueMs = now + period;

  out.id = ++_simId;
  out.timestampMs = now;
  out.length = random(20, 41);                    // 20..40 bytes
  out.rssi = - (float)random(85, 110);            // -85 .. -109 dBm
  out.snr  = (float)random(0, 120) / 10.0f;       // 0.0 .. 12.0 dB

  // Simulate CRC error ~ 8%
  out.crcOk = (random(0, 100) >= 8);
  out.retries = 0;
  return true;
#else
  // ===== Real radio receive =====
  // Non-blocking poll: check if a packet is ready
  int state = _radio->readData(NULL, 0); // peek status
  if (state == RADIOLIB_ERR_RX_TIMEOUT) {
    return false;
  }

  String str;
  state = _radio->readData(str);
  uint32_t now = millis();

  out.id = 0;                 // Unless your sender embeds an ID in payload
  out.timestampMs = now;
  out.length = str.length();
  out.retries = 0;

  // Determine CRC ok based on state
  out.crcOk = (state == RADIOLIB_ERR_NONE);

  // Get RSSI/SNR
  // For SX1262, getPacketStatus gives RSSI/SNR like below:
  float rssi, snr, signalRssi;
  _radio->getPacketStatus(&rssi, &snr, &signalRssi);
  out.rssi = rssi;
  out.snr  = snr;

  // Restart RX for next packet
  _radio->startReceive();
  return true;
#endif
}
