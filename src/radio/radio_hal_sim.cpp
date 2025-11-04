#include "radio_hal.h"
#include <Arduino.h>

// SIMULATED radio
class RadioHAL_Sim : public RadioHAL {
public:
  bool begin(uint32_t freqHz, int, int, int) override {
    Serial.printf("[SIM] Virtual Radio started @ %.1f MHz\n", freqHz / 1e6);
    startMs = millis();
    return true;
  }

  bool send(const uint8_t*, size_t) override {
    delay(5);   // pretend TX delay
    return true;
  }

  int receive(uint8_t* out, size_t maxLen, RadioMetrics& m) override {
    if (millis() - lastRxMs < 40) return -1;   // ~25 Hz fake packets
    lastRxMs = millis();
    counter++;
    if (maxLen >= 2) { out[0] = counter & 0xFF; out[1] = (counter >> 8) & 0xFF; }

    // Simulate gradual fade / recovery
    float phase = (millis() - startMs) / 3000.0;
    m.rssi_dBm = -60 - 15 * sin(phase);          // oscillates −60 → −75 dBm
    m.snr_dB   =  10 - 20 * fabs(sin(phase));    // sometimes strong, sometimes weak
    return 2; // bytes received
  }

  void setOutputPower(int) override {}

private:
  uint32_t startMs = 0, lastRxMs = 0;
  int counter = 0;
};

// Factory function used by main.cpp
RadioHAL* makeRadio() { static RadioHAL_Sim sim; return &sim; }
