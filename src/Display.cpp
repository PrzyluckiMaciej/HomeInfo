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
  const char *label = panelLabel(_screen);

  _display.setTextSize(1);
  _display.setCursor(0, 0);
  _display.print("HomeInfo");

  int16_t x1, y1;
  uint16_t w, h;
  _display.getTextBounds(label, 0, 0, &x1, &y1, &w, &h);

  const int16_t labelX = SCREEN_WIDTH - static_cast<int16_t>(w);
  if (wifi.isConnected()) {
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

ScreenId DisplayManager::currentScreen() const { return _screen; }

namespace {
constexpr int16_t WIPE_CENTER_X = SCREEN_WIDTH / 2;
constexpr int16_t WIPE_CENTER_Y = SCREEN_HEIGHT / 2;
// Radius that reaches all four screen corners from center.
constexpr int16_t WIPE_MAX_RADIUS = 73;

int16_t horizontalHalfWidth(int32_t radiusSq, int32_t dy) {
  const int32_t dySq = dy * dy;
  if (dySq > radiusSq) {
    return -1;
  }

  const int32_t dxMaxSq = radiusSq - dySq;
  int16_t halfWidth = 0;
  while (static_cast<int32_t>(halfWidth + 1) * (halfWidth + 1) <= dxMaxSq) {
    ++halfWidth;
  }
  return halfWidth;
}
} // namespace

void DisplayManager::drawCloseMask(uint8_t step, uint8_t totalSteps) {
  if (step == 0) {
    return;
  }

  if (step >= totalSteps) {
    _display.fillRect(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, SH110X_BLACK);
    return;
  }

  const int16_t radius =
      (WIPE_MAX_RADIUS * static_cast<int16_t>(step)) / totalSteps;
  if (radius > 0) {
    _display.fillCircle(WIPE_CENTER_X, WIPE_CENTER_Y, radius, SH110X_BLACK);
  }
}

void DisplayManager::drawOpenMask(uint8_t step, uint8_t totalSteps) {
  if (step >= totalSteps) {
    return;
  }

  if (step == 0) {
    _display.fillRect(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, SH110X_BLACK);
    return;
  }

  const int16_t radius =
      (WIPE_MAX_RADIUS * static_cast<int16_t>(step)) / totalSteps;
  if (radius <= 0) {
    _display.fillRect(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, SH110X_BLACK);
    return;
  }

  const int32_t radiusSq = static_cast<int32_t>(radius) * radius;

  for (int16_t y = 0; y < SCREEN_HEIGHT; y++) {
    const int16_t halfWidth =
        horizontalHalfWidth(radiusSq, y - WIPE_CENTER_Y);
    if (halfWidth < 0) {
      _display.fillRect(0, y, SCREEN_WIDTH, 1, SH110X_BLACK);
      continue;
    }

    const int16_t left = WIPE_CENTER_X - halfWidth;
    const int16_t right = WIPE_CENTER_X + halfWidth;

    if (left > 0) {
      _display.fillRect(0, y, left, 1, SH110X_BLACK);
    }
    if (right + 1 < SCREEN_WIDTH) {
      _display.fillRect(right + 1, y, SCREEN_WIDTH - right - 1, 1,
                        SH110X_BLACK);
    }
  }
}

void DisplayManager::drawScreen(const TimeService &time, const Sensors &sensors,
                                const WifiManager &wifi) {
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
}

void DisplayManager::playRefreshAnimation(const TimeService &time,
                                          const Sensors &sensors,
                                          const WifiManager &wifi,
                                          void (*refreshWork)()) {
  const uint8_t steps = REFRESH_WIPE_STEPS;

  for (uint8_t step = 0; step <= steps; step++) {
    drawScreen(time, sensors, wifi);
    drawCloseMask(step, steps);
    _display.display();
    delay(REFRESH_WIPE_FRAME_MS);
  }

  if (refreshWork) {
    refreshWork();
  }

  for (uint8_t step = 0; step <= steps; step++) {
    drawScreen(time, sensors, wifi);
    drawOpenMask(step, steps);
    _display.display();
    delay(REFRESH_WIPE_FRAME_MS);
  }

  _lastRenderMs = millis();
}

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
      (_screen == SCREEN_CLOCK) ? DISPLAY_REFRESH : DISPLAY_REFRESH * 2;

  if (!needsRefresh(refreshInterval)) {
    return;
  }

  drawScreen(time, sensors, wifi);
  _display.display();
  _lastRenderMs = millis();
}
