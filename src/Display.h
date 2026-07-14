#pragma once

#include <Adafruit_GFX.h>
#include <Adafruit_SH110X.h>
#include <Arduino.h>
#include <Wire.h>

#include "config.h"

class TimeService;
class Sensors;
class WifiManager;

enum ScreenId : uint8_t {
  SCREEN_CLOCK = 0,
  SCREEN_CLIMATE,
  SCREEN_STATUS,
  SCREEN_COUNT
};

class DisplayManager {
public:
  DisplayManager();

  bool begin();
  void nextScreen();
  void prevScreen();
  void requestRefresh();
  void setRefreshing(bool active);
  ScreenId currentScreen() const;

  void render(const TimeService &time, const Sensors &sensors,
              const WifiManager &wifi);

private:
  Adafruit_SH1106G _display;
  ScreenId _screen = SCREEN_CLOCK;
  uint32_t _lastRenderMs = 0;
  uint8_t _detectedAddr = OLED_I2C_ADDR;

  uint8_t scanI2CAddress();
  const char *panelLabel(ScreenId screen) const;
  void drawNavbar(const WifiManager &wifi);
  void drawClock(const TimeService &time);
  void drawClimate(const Sensors &sensors);
  void drawStatus(const TimeService &time, const Sensors &sensors,
                  const WifiManager &wifi);
  void drawRefreshOverlay();
  bool needsRefresh(uint32_t intervalMs) const;

  bool _refreshing = false;
};
