#include "Display.h"

#include "Sensors.h"
#include "TimeService.h"
#include "WifiManager.h"

DisplayManager::DisplayManager()
    : _display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET) {}

uint8_t DisplayManager::scanI2CAddress() {
  Serial.println("[Display] I2C scan:");
  uint8_t found = 0;

  for (uint8_t addr = 1; addr < 127; addr++) {
    Wire.beginTransmission(addr);
    if (Wire.endTransmission() == 0) {
      Serial.printf("  - 0x%02X\n", addr);
      if (addr == 0x3C || addr == 0x3D) {
        found = addr;
      }
    }
  }

  if (found == 0) {
    Serial.println("[Display] No OLED at 0x3C/0x3D, using default");
    return OLED_I2C_ADDR;
  }

  return found;
}

bool DisplayManager::begin() {
  Wire.begin(PIN_I2C_SDA, PIN_I2C_SCL);
  Wire.setClock(100000);
  _detectedAddr = scanI2CAddress();

  if (!_display.begin(_detectedAddr, true)) {
    Serial.println("[Display] SH1106 init failed");
    return false;
  }

  _display.clearDisplay();
  _display.setTextColor(SH110X_WHITE);
  _display.display();
  Serial.printf("[Display] SH1106 initialized at 0x%02X\n", _detectedAddr);
  return true;
}

const char *DisplayManager::panelLabel(ScreenId screen) const {
  switch (screen) {
  case SCREEN_CLOCK:
    return "Time";
  case SCREEN_CLIMATE:
    return "Climate";
  case SCREEN_STATUS:
    return "Status";
  default:
    return "?";
  }
}

void DisplayManager::drawNavbar(const WifiManager &wifi) {
  const char *label = _refreshing ? "Sync" : panelLabel(_screen);

  _display.setTextSize(1);
  _display.setCursor(0, 0);
  _display.print("HomeInfo");

  int16_t x1, y1;
  uint16_t w, h;
  _display.getTextBounds(label, 0, 0, &x1, &y1, &w, &h);

  const int16_t labelX = SCREEN_WIDTH - static_cast<int16_t>(w);
  if (_refreshing) {
    const bool pulse = (millis() / 300) % 2;
    if (pulse) {
      _display.fillCircle(labelX - 6, 3, 2, SH110X_WHITE);
    } else {
      _display.drawCircle(labelX - 6, 3, 2, SH110X_WHITE);
    }
  } else if (wifi.isConnected()) {
    _display.fillCircle(labelX - 6, 3, 2, SH110X_WHITE);
  } else {
    _display.drawCircle(labelX - 6, 3, 2, SH110X_WHITE);
  }

  _display.setCursor(labelX, 0);
  _display.print(label);

  _display.drawLine(0, NAVBAR_HEIGHT - 1, SCREEN_WIDTH - 1, NAVBAR_HEIGHT - 1,
                    SH110X_WHITE);
}

void DisplayManager::prevScreen() {
  _screen = static_cast<ScreenId>((static_cast<uint8_t>(_screen) +
                                   SCREEN_COUNT - 1) %
                                  SCREEN_COUNT);
  _lastRenderMs = 0;
}

void DisplayManager::nextScreen() {
  _screen = static_cast<ScreenId>((static_cast<uint8_t>(_screen) + 1) %
                                  SCREEN_COUNT);
  _lastRenderMs = 0;
}

void DisplayManager::requestRefresh() { _lastRenderMs = 0; }

void DisplayManager::setRefreshing(bool active) {
  _refreshing = active;
  _lastRenderMs = 0;
}

void DisplayManager::drawRefreshOverlay() {
  static const char *dots[] = {"", ".", "..", "..."};
  const char *dot = dots[(millis() / REFRESH_OVERLAY_MS) % 4];

  _display.fillRect(0, 50, SCREEN_WIDTH, 14, SH110X_WHITE);
  _display.setTextColor(SH110X_BLACK);

  char msg[16];
  snprintf(msg, sizeof(msg), "Updating%s", dot);
  int16_t x1, y1;
  uint16_t w, h;
  _display.setTextSize(1);
  _display.getTextBounds(msg, 0, 0, &x1, &y1, &w, &h);
  _display.setCursor((SCREEN_WIDTH - w) / 2, 53);
  _display.print(msg);

  _display.setTextColor(SH110X_WHITE);
}

ScreenId DisplayManager::currentScreen() const { return _screen; }

bool DisplayManager::needsRefresh(uint32_t intervalMs) const {
  return (millis() - _lastRenderMs) >= intervalMs;
}

void DisplayManager::drawClock(const TimeService &time) {
  char clockBuf[12];
  char dateBuf[20];

  time.getClockString(clockBuf, sizeof(clockBuf));
  time.getDateString(dateBuf, sizeof(dateBuf));

  _display.setTextSize(2);
  int16_t x1, y1;
  uint16_t w, h;
  _display.getTextBounds(clockBuf, 0, 0, &x1, &y1, &w, &h);
  _display.setCursor((SCREEN_WIDTH - w) / 2, CONTENT_TOP + 8);
  _display.print(clockBuf);

  _display.setTextSize(1);
  _display.getTextBounds(dateBuf, 0, 0, &x1, &y1, &w, &h);
  _display.setCursor((SCREEN_WIDTH - w) / 2, 54);
  _display.print(dateBuf);
}

void DisplayManager::drawClimate(const Sensors &sensors) {
  _display.setTextSize(1);
  _display.setCursor(0, CONTENT_TOP);
  _display.print("Temperature");

  _display.setTextSize(3);
  _display.setCursor(0, CONTENT_TOP + 12);
  if (sensors.tempValid()) {
    _display.printf("%.1f C", sensors.temperatureC());
  } else {
    _display.print("---");
  }

  _display.setTextSize(1);
  _display.setCursor(0, 54);
  _display.print("Humidity: ");
  if (sensors.humidityValid()) {
    _display.printf("%.0f%% RH", sensors.humidityPct());
  } else {
    _display.print("---");
  }

  if (!sensors.isHealthy()) {
    _display.setCursor(90, CONTENT_TOP);
    _display.print("STALE");
  }
}

void DisplayManager::drawStatus(const TimeService &time,
                                const Sensors &sensors,
                                const WifiManager &wifi) {
  char uptimeBuf[20];
  time.getUptimeString(uptimeBuf, sizeof(uptimeBuf));

  _display.setTextSize(1);
  _display.setCursor(0, CONTENT_TOP);
  _display.printf("IP: %s\n", wifi.localIp().c_str());

  if (wifi.isConnected()) {
    _display.printf("WiFi: %d dBm\n", wifi.rssi());
  } else {
    _display.println("WiFi: offline");
  }

  _display.printf("Time: %s\n", time.timeSynced() ? "synced" : "no sync");
  _display.printf("Sensors: %ds ago\n", sensors.lastReadAgeMs() / 1000);
  _display.print("Up: ");
  _display.print(uptimeBuf);
}

void DisplayManager::render(const TimeService &time, const Sensors &sensors,
                            const WifiManager &wifi) {
  const uint32_t refreshInterval =
      _refreshing ? REFRESH_OVERLAY_MS
                  : ((_screen == SCREEN_CLOCK) ? DISPLAY_REFRESH
                                               : DISPLAY_REFRESH * 2);

  if (!needsRefresh(refreshInterval)) {
    return;
  }

  _display.clearDisplay();
  drawNavbar(wifi);

  switch (_screen) {
  case SCREEN_CLOCK:
    drawClock(time);
    break;
  case SCREEN_CLIMATE:
    drawClimate(sensors);
    break;
  case SCREEN_STATUS:
    drawStatus(time, sensors, wifi);
    break;
  default:
    break;
  }

  if (_refreshing) {
    drawRefreshOverlay();
  }

  _display.display();
  _lastRenderMs = millis();
}
