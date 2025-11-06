#pragma once
#include <Arduino.h>
#include <FS.h>
#include <SPIFFS.h>

class CSVLogger {
  public:
    static bool begin() {
      if (_started) return true;
      if (!SPIFFS.begin(true)) {
        _spiffsOk = false;
        _started = true;
        return false;
      }
      _spiffsOk = true;
      _started = true;

      if (!SPIFFS.exists(CSV_FILENAME)) {
        File f = SPIFFS.open(CSV_FILENAME, FILE_WRITE);
        if (f) {
          f.println("packet_id,timestamp_ms,length,crc_ok,rssi_dbm,snr_db,inter_arrival_ms,avg_jitter_ms,retries,link_health_pct");
          f.close();
        }
      }
      return true;
    }

    static void log(uint32_t packetId,
                    uint32_t tsMs,
                    int length,
                    bool crcOk,
                    float rssi,
                    float snr,
                    uint32_t interMs,
                    float avgJitter,
                    uint16_t retries,
                    float healthPct) {
      String line = String(packetId) + "," + String(tsMs) + "," + String(length) + "," +
                    String(crcOk ? 1 : 0) + "," + String(rssi, 2) + "," + String(snr, 2) + "," +
                    String(interMs) + "," + String(avgJitter, 2) + "," +
                    String(retries) + "," + String(healthPct, 1);

      if (_spiffsOk) {
        File f = SPIFFS.open(CSV_FILENAME, FILE_APPEND);
        if (f) {
          f.println(line);
          f.close();
          return;
        }
      }
      // Fallback to Serial CSV
      Serial.println(line);
    }

  private:
    static inline bool _started = false;
    static inline bool _spiffsOk = false;
};
