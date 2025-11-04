#pragma once
#include <Arduino.h>

class CsvLogger {
public:
  static void header() {
    Serial.println("ms,role,seq,rxlen,rssi_dBm,snr_dB,state");
  }
  static void log(uint32_t ms, const char* role, int seq, int rxlen,
                  float rssi, float snr, const char* state) {
    Serial.printf("%lu,%s,%d,%d,%.1f,%.1f,%s\n",
      (unsigned long)ms, role, seq, rxlen, rssi, snr, state);
  }
};
