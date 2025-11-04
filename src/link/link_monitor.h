#pragma once
#include <stdint.h>
#include <math.h>

class LinkMonitor {
public:
  LinkMonitor(uint32_t windowMs = 500) : windowMs_(windowMs) {}

  void onRxPacket(float rssi_dBm, float snr_dB, uint32_t nowMs) {
    pktCount_++;
    lastRxMs_ = nowMs;
    const float a = 0.2f;
if (isnan(rssiAvg_)) rssiAvg_ = rssi_dBm; else rssiAvg_ = a * rssi_dBm + (1 - a) * rssiAvg_;
if (isnan(snrAvg_))  snrAvg_  = snr_dB;   else snrAvg_  = a * snr_dB   + (1 - a) * snrAvg_;

  }

  void tick(uint32_t nowMs) {
    uint32_t gap = nowMs - lastRxMs_;
    loss_ = (gap > windowMs_) ? 1.f : 0.f; // 1 = lost
  }

  float rssiAvg() const { return rssiAvg_; }
  float snrAvg()  const { return snrAvg_;  }
  float loss()    const { return loss_;    }

private:
  uint32_t windowMs_, lastRxMs_ = 0;
  uint32_t pktCount_ = 0;
  float rssiAvg_ = NAN, snrAvg_ = NAN, loss_ = 0;
};
