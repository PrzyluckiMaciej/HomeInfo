#include "TimeService.h"

#include <time.h>

#include "config.h"

void TimeService::applyTimezone() {
  setenv("TZ", TZ_INFO, 1);
  tzset();
}

bool TimeService::waitForSync(uint32_t timeoutMs) {
  const uint32_t start = millis();
  while ((millis() - start) < timeoutMs) {
    time_t now = time(nullptr);
    if (now > 1000000000L) {
      return true;
    }
    delay(100);
  }
  return false;
}

void TimeService::begin() {
  _bootMs = millis();
  applyTimezone();

  configTime(0, 0, NTP_SERVER_PRIMARY, NTP_SERVER_SECONDARY);
  Serial.println("[Time] Waiting for NTP sync...");

  _synced = waitForSync(10000);
  _lastSyncMs = millis();

  if (_synced) {
    char buf[32];
    getTimeString(buf, sizeof(buf));
    getDateString(buf + 16, sizeof(buf) - 16);
    Serial.printf("[Time] Synced: %s %s\n", buf, buf + 16);
  } else {
    Serial.println("[Time] NTP sync failed — will retry in background");
  }
}

void TimeService::loop() {
  const uint32_t now = millis();

  if (!_synced) {
    if (waitForSync(0)) {
      _synced = true;
      _lastSyncMs = now;
      Serial.println("[Time] NTP sync acquired");
    }
    return;
  }

  if ((now - _lastSyncMs) >= NTP_RESYNC_INTERVAL) {
    Serial.println("[Time] Periodic NTP resync");
    configTime(0, 0, NTP_SERVER_PRIMARY, NTP_SERVER_SECONDARY);
    if (waitForSync(5000)) {
      _lastSyncMs = now;
    }
  }
}

void TimeService::forceResync() {
  Serial.println("[Time] Force NTP resync requested");
  configTime(0, 0, NTP_SERVER_PRIMARY, NTP_SERVER_SECONDARY);
  _synced = waitForSync(10000);
  _lastSyncMs = millis();
}

bool TimeService::timeSynced() const { return _synced; }

void TimeService::getTimeString(char *buf, size_t len) const {
  if (!_synced || len == 0) {
    if (len > 0) {
      snprintf(buf, len, "--:--");
    }
    return;
  }

  time_t now = time(nullptr);
  struct tm timeinfo;
  localtime_r(&now, &timeinfo);
  strftime(buf, len, "%H:%M", &timeinfo);
}

void TimeService::getClockString(char *buf, size_t len) const {
  if (!_synced || len == 0) {
    if (len > 0) {
      snprintf(buf, len, "--:--:--");
    }
    return;
  }

  time_t now = time(nullptr);
  struct tm timeinfo;
  localtime_r(&now, &timeinfo);
  strftime(buf, len, "%H:%M:%S", &timeinfo);
}

void TimeService::getDateString(char *buf, size_t len) const {
  if (!_synced || len == 0) {
    if (len > 0) {
      snprintf(buf, len, "Waiting for NTP");
    }
    return;
  }

  time_t now = time(nullptr);
  struct tm timeinfo;
  localtime_r(&now, &timeinfo);
  strftime(buf, len, "%a %d %b %Y", &timeinfo);
}

void TimeService::getUptimeString(char *buf, size_t len) const {
  const uint32_t uptimeSec = (millis() - _bootMs) / 1000;
  const uint32_t hours = uptimeSec / 3600;
  const uint32_t minutes = (uptimeSec % 3600) / 60;
  const uint32_t seconds = uptimeSec % 60;
  snprintf(buf, len, "%uh %02um %02us", hours, minutes, seconds);
}
