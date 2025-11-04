#pragma once
#include "link_monitor.h"
#include <Arduino.h>

enum class LinkState { NORMAL, DEGRADED, SWITCHING, STABILIZING };

struct FsmParams {
  float snrDegraded = -7.0f;
  float snrSwitch   = -10.0f;
  uint32_t dwellDegradedMs = 300;
  uint32_t dwellSwitchMs   = 200;
  uint32_t stabilizeOkMs   = 1000;
};

class FailoverFSM {
public:
  FailoverFSM(const FsmParams& p) : P(p) {}

  void tick(LinkMonitor& mon, uint32_t nowMs) {
    float snr = mon.snrAvg();

    switch (state_) {
      case LinkState::NORMAL:
        if (!isnan(snr) && snr < P.snrDegraded) {
          if (t0_ == 0) t0_ = nowMs;
          if (nowMs - t0_ > P.dwellDegradedMs)
            transition(LinkState::DEGRADED, nowMs, " DEGRADED");
        } else t0_ = 0;
        break;

      case LinkState::DEGRADED:
        if (!isnan(snr) && snr < P.snrSwitch) {
          if (t1_ == 0) t1_ = nowMs;
          if (nowMs - t1_ > P.dwellSwitchMs)
            transition(LinkState::SWITCHING, nowMs, " SWITCHING");
        } else if (snr >= P.snrDegraded) {
          transition(LinkState::NORMAL, nowMs, "DEGRADED - NORMAL");
        }
        break;

      case LinkState::SWITCHING:
        transition(LinkState::STABILIZING, nowMs, "SWITCH DONE - STABILIZING");
        break;

      case LinkState::STABILIZING:
        if (!isnan(snr) && snr >= P.snrDegraded) {
          if (t2_ == 0) t2_ = nowMs;
          if (nowMs - t2_ > P.stabilizeOkMs)
            transition(LinkState::NORMAL, nowMs, "STABLE - NORMAL");
        } else t2_ = 0;
        break;
    }
  }

  LinkState state() const { return state_; }

private:
  void transition(LinkState s, uint32_t ms, const char* msg) {
    Serial.printf("[FSM] %s @%lu ms\n", msg, (unsigned long)ms);
    state_ = s;
    t0_ = t1_ = t2_ = 0;
  }

  const FsmParams P;
  LinkState state_ = LinkState::NORMAL;
  uint32_t t0_=0, t1_=0, t2_=0;
};
