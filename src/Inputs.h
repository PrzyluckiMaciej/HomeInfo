#pragma once

#include <Arduino.h>

class Inputs {
public:
  void begin();
  void loop();

  bool wasPrevPressed();
  bool wasNextPressed();
  bool consumeHoldRefresh();

  void updateLed(bool wifiConnected, bool wifiConnecting, bool sensorsHealthy);

private:
  bool _prevTap = false;
  bool _nextTap = false;
  bool _holdRefresh = false;

  bool _btnPrevStable = true;
  bool _btnNextStable = true;
  uint32_t _btnPrevLastChangeMs = 0;
  uint32_t _btnNextLastChangeMs = 0;
  uint32_t _btnPrevPressStartMs = 0;
  uint32_t _btnNextPressStartMs = 0;
  bool _btnPrevHoldFired = false;
  bool _btnNextHoldFired = false;

  uint32_t _ledLastToggleMs = 0;
  bool _ledState = false;

  void updateButton(uint8_t pin, bool &stable, uint32_t &lastChangeMs,
                    uint32_t &pressStartMs, bool &holdFired, bool &tapPending);
};
