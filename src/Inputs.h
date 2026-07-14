#pragma once

#include <Arduino.h>

class Inputs {
public:
  void begin();
  void loop();

  bool motionDetected() const;
  bool wasNextPressed();
  bool wasModePressed();
  bool consumeNtpResyncRequest();

  void toggleAutoSleep();
  bool autoSleepEnabled() const;

  bool shouldWakeDisplay() const;
  bool shouldSleepDisplay() const;

  void updateLed(bool wifiConnected, bool wifiConnecting, bool sensorsHealthy,
                 bool displayAwake);

private:
  bool _autoSleepEnabled = true;
  bool _motionDetected = false;
  uint32_t _lastActivityMs = 0;

  bool _nextPressed = false;
  bool _modePressed = false;
  bool _ntpResyncRequested = false;

  uint32_t _lastModeTapMs = 0;
  uint8_t _modeTapCount = 0;
  bool _pendingSingleTap = false;

  bool _btnNextStable = true;
  bool _btnModeStable = true;
  uint32_t _btnNextLastChangeMs = 0;
  uint32_t _btnModeLastChangeMs = 0;

  uint32_t _ledLastToggleMs = 0;
  bool _ledState = false;
  uint8_t _ledPattern = 0;

  bool readDebounced(uint8_t pin, bool &stable, uint32_t &lastChangeMs);
  void registerActivity();
};
