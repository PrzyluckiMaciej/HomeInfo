#pragma once

#include <Arduino.h>

class Inputs {
public:
  void begin();
  void loop();

  bool wasNextPressed();
  bool consumeNtpResyncRequest();

  void updateLed(bool wifiConnected, bool wifiConnecting, bool sensorsHealthy);

private:
  bool _nextPressed = false;
  bool _ntpResyncRequested = false;

  uint32_t _lastModeTapMs = 0;
  uint8_t _modeTapCount = 0;

  bool _btnNextStable = true;
  bool _btnModeStable = true;
  uint32_t _btnNextLastChangeMs = 0;
  uint32_t _btnModeLastChangeMs = 0;

  uint32_t _ledLastToggleMs = 0;
  bool _ledState = false;

  bool readDebounced(uint8_t pin, bool &stable, uint32_t &lastChangeMs);
};
