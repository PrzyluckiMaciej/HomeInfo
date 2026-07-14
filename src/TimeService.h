#pragma once

#include <Arduino.h>

class TimeService {
public:
  void begin();
  void loop();

  bool timeSynced() const;
  void forceResync();

  void getTimeString(char *buf, size_t len) const;
  void getSecondsString(char *buf, size_t len) const;
  void getDateString(char *buf, size_t len) const;
  void getUptimeString(char *buf, size_t len) const;

private:
  bool _synced = false;
  uint32_t _bootMs = 0;
  uint32_t _lastSyncMs = 0;

  void applyTimezone();
  bool waitForSync(uint32_t timeoutMs);
};
