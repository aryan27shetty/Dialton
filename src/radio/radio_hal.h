#pragma once
#include <Arduino.h>
#include <stdint.h>

// Struct holds signal metrics
struct RadioMetrics {
  float rssi_dBm = NAN;   
  float snr_dB   = NAN;   
};

// Base class (HAL)
class RadioHAL {
public:
  virtual ~RadioHAL() {}
  virtual bool begin(uint32_t freqHz, int bw_kHz, int sf, int cr_num) = 0;
  virtual bool send(const uint8_t* data, size_t len) = 0;
  virtual int  receive(uint8_t* out, size_t maxLen, RadioMetrics& m) = 0;
  virtual void setOutputPower(int dBm) = 0;
  virtual void loop() {}
};
