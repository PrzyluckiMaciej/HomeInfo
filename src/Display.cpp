#include "Display.h"

#include "Inputs.h"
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
  _detectedAddr = scanI2CAddress();

  if (!_display.begin(SSD1306_SWITCHCAPVCC, _detectedAddr)) {
    Serial.println("[Display] SSD1306 init failed");
    return false;
  }

  _display.clearDisplay();
  _display.setTextColor(SSD1306_WHITE);
  _display.display();
  Serial.printf("[Display] Initialized at 0x%02X\n", _detectedAddr);
  return true;
}

void DisplayManager::wake() {
  if (_awake) {
    return;
  }

  _awake = true;
  _display.ssd1306_command(SSD1306_DISPLAYON);
  _lastRenderMs = 0;
}

void DisplayManager::sleep() {
  if (!_awake) {
    return;
  }

  _awake = false;
  _display.clearDisplay();
  _display.display();
  _display.ssd1306_command(SSD1306_DISPLAYOFF);
}

bool DisplayManager::isAwake() const { return _awake; }

void DisplayManager::nextScreen() {
  _screen = static_cast<ScreenId>((static_cast<uint8_t>(_screen) + 1) %
                                  SCREEN_COUNT);
  _lastRenderMs = 0;
}

ScreenId DisplayManager::currentScreen() const { return _screen; }

bool DisplayManager::needsRefresh(uint32_t intervalMs) const {
  return (millis() - _lastRenderMs) >= intervalMs;
}

void DisplayManager::drawClock(const TimeService &time,
                               const WifiManager &wifi) {
  char timeBuf[8];
  char secBuf[4];
  char dateBuf[20];

  time.getTimeString(timeBuf, sizeof(timeBuf));
  time.getSecondsString(secBuf, sizeof(secBuf));
  time.getDateString(dateBuf, sizeof(dateBuf));

  _display.setTextSize(1);
  _display.setCursor(0, 0);
  _display.print("HomeInfo");

  if (wifi.isConnected()) {
    _display.fillCircle(118, 4, 3, SSD1306_WHITE);
  } else {
    _display.drawCircle(118, 4, 3, SSD1306_WHITE);
  }

  _display.setTextSize(4);
  _display.setCursor(4, 18);
  _display.print(timeBuf);

  _display.setTextSize(2);
  _display.setCursor(108, 30);
  _display.print(secBuf);

  _display.setTextSize(1);
  _display.setCursor(0, 54);
  _display.print(dateBuf);
}

void DisplayManager::drawClimate(const Sensors &sensors) {
  _display.setTextSize(1);
  _display.setCursor(0, 0);
  _display.print("Climate");

  _display.setTextSize(1);
  _display.setCursor(0, 16);
  _display.print("Temperature");

  _display.setTextSize(3);
  _display.setCursor(0, 28);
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
    _display.setCursor(90, 0);
    _display.print("STALE");
  }
}

void DisplayManager::drawStatus(const TimeService &time,
                                const Sensors &sensors,
                                const WifiManager &wifi,
                                const Inputs &inputs) {
  char uptimeBuf[20];
  time.getUptimeString(uptimeBuf, sizeof(uptimeBuf));

  _display.setTextSize(1);
  _display.setCursor(0, 0);
  _display.println("Status");

  _display.printf("IP: %s\n", wifi.localIp().c_str());

  if (wifi.isConnected()) {
    _display.printf("WiFi: %d dBm\n", wifi.rssi());
  } else {
    _display.println("WiFi: offline");
  }

  _display.printf("Time: %s\n", time.timeSynced() ? "synced" : "no sync");
  _display.printf("Motion: %s\n", inputs.motionDetected() ? "yes" : "no");
  _display.printf("Sleep: %s\n",
                  inputs.autoSleepEnabled() ? "auto" : "always on");
  _display.printf("Sensors: %ds ago\n", sensors.lastReadAgeMs() / 1000);
  _display.print("Up: ");
  _display.print(uptimeBuf);
}

void DisplayManager::render(const TimeService &time, const Sensors &sensors,
                            const WifiManager &wifi, const Inputs &inputs) {
  if (!_awake) {
    return;
  }

  const uint32_t refreshInterval =
      (_screen == SCREEN_CLOCK) ? DISPLAY_REFRESH : DISPLAY_REFRESH * 2;

  if (!needsRefresh(refreshInterval)) {
    return;
  }

  _display.clearDisplay();

  switch (_screen) {
  case SCREEN_CLOCK:
    drawClock(time, wifi);
    break;
  case SCREEN_CLIMATE:
    drawClimate(sensors);
    break;
  case SCREEN_STATUS:
    drawStatus(time, sensors, wifi, inputs);
    break;
  default:
    break;
  }

  _display.display();
  _lastRenderMs = millis();
}
