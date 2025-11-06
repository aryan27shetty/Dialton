#pragma once
#include <Arduino.h>
#include "../config_pins.h"

struct RadioPacket {
  uint32_t id;
  uint32_t timestampMs;
  int      length;
  bool     crcOk;
  float    rssi;
  float    snr;
  uint16_t retries; // not used in LoRa without ACKs; kept for future
  // payload could go here if needed
};

class RadioHAL {
  public:
    bool begin();
    bool receiveOnce(RadioPacket& out);  // non-blocking; returns true if a packet was received
    void loopBackground() {}             // reserved

  private:
    // SIM state
    uint32_t _simNextDueMs = 0;
    uint32_t _simId = 0;
};
