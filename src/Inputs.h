#pragma once

#include <Arduino.h>

class Inputs {
public:
  void begin();
  void loop();

  bool wasPrevPressed();
  bool wasNextPressed();

  void updateLed(bool wifiConnected, bool wifiConnecting, bool sensorsHealthy);

private:
  bool _prevPressed = false;
  bool _nextPressed = false;

  bool _btnPrevStable = true;
  bool _btnNextStable = true;
  uint32_t _btnPrevLastChangeMs = 0;
  uint32_t _btnNextLastChangeMs = 0;

  uint32_t _ledLastToggleMs = 0;
  bool _ledState = false;

  bool readDebounced(uint8_t pin, bool &stable, uint32_t &lastChangeMs);
};
