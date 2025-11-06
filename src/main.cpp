#include <Arduino.h>
#include "config_pins.h"
#include "io/csv_logger.h"
#include "link/link_monitor.h"
#include "link/failover_fsm.h"
#include "radio/radio_hal.h"

LinkMonitor   gMon;
FailoverFSM   gFsm;
RadioHAL      gRadio;

void setup() {
  Serial.begin(SERIAL_BAUD);
  while (!Serial) { delay(10); }

  Serial.println("\n=== Dilaton Failover Checker ===");
#ifdef SIMULATE
  Serial.println("[MODE] SIMULATION (no hardware required)");
#else
  Serial.println("[MODE] REAL RADIO (SX1262 @ 433 MHz)");
#endif

  CSVLogger::begin();
  gMon.reset();
  gFsm.begin();

  if (!gRadio.begin()) {
    Serial.println("[ERROR] Radio init failed. In SIM mode this should not happen.");
  }
}

void loop() {
  RadioPacket pkt;
  if (gRadio.receiveOnce(pkt)) {
    // Update link stats
    gMon.onPacket(pkt.timestampMs, pkt.crcOk, pkt.retries, pkt.length, pkt.rssi, pkt.snr);

    // Compute health (also printed)
    float health = gMon.linkHealthPct();

    // Pretty print
    gMon.printStatus(pkt.id, pkt.crcOk);

    // CSV log (SPIFFS or Serial fallback)
    CSVLogger::log(
      pkt.id,
      pkt.timestampMs,
      pkt.length,
      pkt.crcOk,
      pkt.rssi,
      pkt.snr,
      gMon.getLastInterMs(),
      gMon.getAvgJitterMs(),
      pkt.retries,
      health
    );

    // Update FSM
    gFsm.update(gMon);
    gFsm.print();
  }

  // background
  delay(5);
}
