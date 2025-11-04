#include <Arduino.h>
#include"radio/radio_hal.h"
#include "config_pins.h"
#include "io/csv_logger.h"
#include "link/link_monitor.h"
#include "link/failover_fsm.h"

class RadioHAL;  // forward
RadioHAL* makeRadio();

#ifndef ROLE_RX
#define ROLE_RX 1
#endif
#ifndef LORA_FREQ_HZ
#define LORA_FREQ_HZ 915000000
#endif
#ifndef LORA_BW
#define LORA_BW 250
#endif
#ifndef LORA_SF
#define LORA_SF 7
#endif
#ifndef LORA_CR
#define LORA_CR 5
#endif

RadioHAL* radio = nullptr;
LinkMonitor monitor(500);
FsmParams fsmParams;
FailoverFSM fsm(fsmParams);

int seq = 0;
uint32_t lastTxMs = 0;
const uint32_t TX_PERIOD_MS = 1000 / 31;

const char* stateName(LinkState s) {
  switch (s) {
    case LinkState::NORMAL: return "NORMAL";
    case LinkState::DEGRADED: return "DEGRADED";
    case LinkState::SWITCHING: return "SWITCHING";
    case LinkState::STABILIZING: return "STABILIZING";
  }
  return "?";
}

void setup() {
  Serial.begin(115200);
  delay(1000);
  Serial.println("\n=== Dilaton Failover Checker (Simulation) ===");
  Serial.printf("Freq %lu Hz  BW %dkHz  SF %d  CR 4/%d\n",
    (unsigned long)LORA_FREQ_HZ, LORA_BW, LORA_SF, LORA_CR);

  radio = makeRadio();
  radio->begin(LORA_FREQ_HZ, LORA_BW, LORA_SF, LORA_CR);
  CsvLogger::header();
}

void loop() {
  uint32_t now = millis();

#if ROLE_RX
  uint8_t buf[16];
  RadioMetrics m;
  int len = radio->receive(buf, sizeof(buf), m);
  if (len > 0) {
    int rxSeq = buf[0] | (buf[1] << 8);
    monitor.onRxPacket(m.rssi_dBm, m.snr_dB, now);
    CsvLogger::log(now, "RX", rxSeq, len, m.rssi_dBm, m.snr_dB, stateName(fsm.state()));
  }
  monitor.tick(now);
  fsm.tick(monitor, now);
#else
  if (now - lastTxMs >= TX_PERIOD_MS) {
    lastTxMs = now;
    uint8_t pkt[4] = { (uint8_t)seq, (uint8_t)(seq >> 8), 0xAA, 0x55 };
    radio->send(pkt, sizeof(pkt));
    CsvLogger::log(now, "TX", seq, sizeof(pkt), NAN, NAN, stateName(fsm.state()));
    seq++;
  }
#endif
}
