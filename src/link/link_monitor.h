#pragma once
#include <Arduino.h>
#include "../config_pins.h"

class LinkMonitor {
  public:
    void reset() {
      totalPackets = 0;
      crcFails = 0;
      lastArrivalMs = 0;
      avgJitterMs = 0.0f;
      retriesTotal = 0;
    }

    // Call this per packet
    void onPacket(uint32_t arrivalMs, bool crcOk, uint16_t retries, int length, float rssi, float snr) {
      totalPackets++;
      if (!crcOk) crcFails++;
      retriesTotal += retries;

      uint32_t inter = (lastArrivalMs == 0) ? 0 : (arrivalMs - lastArrivalMs);
      lastArrivalMs = arrivalMs;

      // Exponential moving average for jitter
      if (inter > 0) {
        const float alpha = 0.2f; // smoothing
        avgJitterMs = (avgJitterMs == 0.0f) ? inter : (alpha * inter + (1 - alpha) * avgJitterMs);
      }

      lastLen = length;
      lastRSSI = rssi;
      lastSNR = snr;
      lastInterMs = inter;
    }

    float crcFailPct() const {
      if (totalPackets == 0) return 0.0f;
      return (100.0f * crcFails) / (float)totalPackets;
    }

    // Simple interpretable score 0..100
    float linkHealthPct() const {
      float health = 100.0f;

      // Penalize CRC failures (up to 60 points)
      health -= constrain(crcFailPct(), 0.0f, 100.0f) * 0.6f;

      // Penalize jitter (up to ~30 points for very high jitter)
      float jitterPenalty = (avgJitterMs / (float)JITTER_BAD_MS);
      jitterPenalty = constrain(jitterPenalty, 0.0f, 1.5f); // cap
      health -= jitterPenalty * 30.0f;

      // Bonus for good SNR/RSSI (small)
      if (lastSNR > 8)    health += 2.0f;
      if (lastRSSI > -90) health += 2.0f;

      // Clamp
      if (health < 0) health = 0;
      if (health > 100) health = 100;
      return health;
    }

    // For printing
    void printStatus(uint32_t packetId, bool crcOk) const {
      Serial.println();
      Serial.printf("Packet #%lu\n", (unsigned long)packetId);
      Serial.printf("Length: %d bytes\n", lastLen);
      Serial.printf("RSSI: %.1f dBm  SNR: %.1f dB\n", lastRSSI, lastSNR);
      Serial.printf("CRC: %s\n", crcOk ? "OK" : "FAIL");
      Serial.printf("Arrival Time: %lu ms\n", (unsigned long)lastArrivalMs);
      Serial.printf("Inter-arrival Jitter: %lu ms  Avg Jitter: %.1f ms\n", (unsigned long)lastInterMs, avgJitterMs);
      Serial.printf("CRC Fail Rate: %.1f%%\n", crcFailPct());
      Serial.printf("Link Health: %.1f%%\n", linkHealthPct());
    }

    // Expose a few fields for logging
    uint32_t getLastInterMs() const { return lastInterMs; }
    float    getAvgJitterMs() const { return avgJitterMs; }

    // Counters
    uint32_t totalPackets = 0;
    uint32_t crcFails = 0;
    uint32_t retriesTotal = 0;

    // Lasts
    uint32_t lastArrivalMs = 0;
    uint32_t lastInterMs = 0;
    int      lastLen = 0;
    float    lastRSSI = -127.0f;
    float    lastSNR  = 0.0f;

  private:
    template<typename T> static T constrain(T x, T a, T b) {
      return (x < a) ? a : (x > b) ? b : x;
    }
};
