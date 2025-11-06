#pragma once
#include <Arduino.h>
#include "link_monitor.h"
#include "../config_pins.h"

enum class FailoverState { PRIMARY, DEGRADED, FAILOVER };

class FailoverFSM {
  public:
    void begin() {
      state = FailoverState::PRIMARY;
      belowThresholdSince = 0;
    }

    void update(const LinkMonitor& mon) {
      float health = mon.linkHealthPct();
      uint32_t now = millis();

      switch (state) {
        case FailoverState::PRIMARY:
          if (health < HEALTH_FAILOVER_MIN) {
            if (belowThresholdSince == 0) belowThresholdSince = now;
            if (now - belowThresholdSince > 3000) state = FailoverState::DEGRADED;
          } else {
            belowThresholdSince = 0;
          }
          break;

        case FailoverState::DEGRADED:
          if (health < HEALTH_FAILOVER_MIN) {
            if (now - belowThresholdSince > 7000) state = FailoverState::FAILOVER;
          } else {
            state = FailoverState::PRIMARY;
            belowThresholdSince = 0;
          }
          break;

        case FailoverState::FAILOVER:
          // Remain until health is consistently > threshold
          if (health > (HEALTH_FAILOVER_MIN + 10)) {
            // require 5s above threshold to recover
            if (recoverSince == 0) recoverSince = now;
            if (now - recoverSince > 5000) {
              state = FailoverState::PRIMARY;
              belowThresholdSince = 0;
              recoverSince = 0;
            }
          } else {
            recoverSince = 0;
          }
          break;
      }
    }

    FailoverState get() const { return state; }

    void print() const {
      const char* name = (state == FailoverState::PRIMARY) ? "PRIMARY" :
                         (state == FailoverState::DEGRADED) ? "DEGRADED" : "FAILOVER";
      Serial.printf("[FSM] State: %s\n", name);
    }

  private:
    FailoverState state = FailoverState::PRIMARY;
    uint32_t belowThresholdSince = 0;
    uint32_t recoverSince = 0;
};
