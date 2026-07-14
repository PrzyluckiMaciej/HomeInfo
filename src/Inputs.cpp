#include "Inputs.h"

#include "config.h"

void Inputs::begin() {
  pinMode(PIN_PIR, INPUT);
  pinMode(PIN_BTN_NEXT, INPUT_PULLUP);
  pinMode(PIN_BTN_MODE, INPUT_PULLUP);
  pinMode(PIN_LED_STATUS, OUTPUT);
  digitalWrite(PIN_LED_STATUS, LOW);

  _lastActivityMs = millis();
}

bool Inputs::readDebounced(uint8_t pin, bool &stable, uint32_t &lastChangeMs) {
  const bool reading = digitalRead(pin) == LOW;
  const uint32_t now = millis();

  if (reading != stable) {
    if ((now - lastChangeMs) >= BUTTON_DEBOUNCE_MS) {
      stable = reading;
      lastChangeMs = now;
      if (reading) {
        return true;
      }
    }
  } else {
    lastChangeMs = now;
  }

  return false;
}

void Inputs::registerActivity() { _lastActivityMs = millis(); }

void Inputs::loop() {
  _motionDetected = digitalRead(PIN_PIR) == HIGH;
  if (_motionDetected) {
    registerActivity();
  }

  if (readDebounced(PIN_BTN_NEXT, _btnNextStable, _btnNextLastChangeMs)) {
    _nextPressed = true;
    registerActivity();
  }

  if (readDebounced(PIN_BTN_MODE, _btnModeStable, _btnModeLastChangeMs)) {
    registerActivity();

    const uint32_t now = millis();
    if ((now - _lastModeTapMs) <= DOUBLE_TAP_WINDOW_MS) {
      _modeTapCount++;
      if (_modeTapCount >= 2) {
        _ntpResyncRequested = true;
        _pendingSingleTap = false;
        _modeTapCount = 0;
      }
    } else {
      _modeTapCount = 1;
      _pendingSingleTap = true;
    }
    _lastModeTapMs = now;
  }

  if (_pendingSingleTap &&
      (millis() - _lastModeTapMs) > DOUBLE_TAP_WINDOW_MS) {
    _modePressed = true;
    _pendingSingleTap = false;
    _modeTapCount = 0;
  }
}

bool Inputs::motionDetected() const { return _motionDetected; }

bool Inputs::wasNextPressed() {
  if (!_nextPressed) {
    return false;
  }
  _nextPressed = false;
  return true;
}

bool Inputs::wasModePressed() {
  if (!_modePressed) {
    return false;
  }
  _modePressed = false;
  return true;
}

bool Inputs::consumeNtpResyncRequest() {
  if (!_ntpResyncRequested) {
    return false;
  }
  _ntpResyncRequested = false;
  return true;
}

void Inputs::toggleAutoSleep() {
  _autoSleepEnabled = !_autoSleepEnabled;
  registerActivity();
  Serial.printf("[Inputs] Auto-sleep %s\n",
                _autoSleepEnabled ? "enabled" : "disabled");
}

bool Inputs::autoSleepEnabled() const { return _autoSleepEnabled; }

bool Inputs::shouldWakeDisplay() const {
  if (!_autoSleepEnabled) {
    return true;
  }
  return (millis() - _lastActivityMs) < PIR_IDLE_TIMEOUT;
}

bool Inputs::shouldSleepDisplay() const {
  if (!_autoSleepEnabled) {
    return false;
  }
  return (millis() - _lastActivityMs) >= PIR_IDLE_TIMEOUT;
}

void Inputs::updateLed(bool wifiConnected, bool wifiConnecting,
                       bool sensorsHealthy, bool displayAwake) {
  if (!displayAwake) {
    digitalWrite(PIN_LED_STATUS, LOW);
    return;
  }

  uint8_t pattern = 0;
  if (wifiConnecting) {
    pattern = 1;
  } else if (!wifiConnected) {
    pattern = 1;
  } else if (!sensorsHealthy) {
    pattern = 2;
  } else {
    digitalWrite(PIN_LED_STATUS, HIGH);
    return;
  }

  const uint32_t interval =
      (pattern == 1) ? LED_BLINK_FAST_MS : LED_BLINK_SLOW_MS;
  const uint32_t now = millis();

  if ((now - _ledLastToggleMs) >= interval) {
    _ledLastToggleMs = now;
    _ledState = !_ledState;
    digitalWrite(PIN_LED_STATUS, _ledState ? HIGH : LOW);
  }
}
