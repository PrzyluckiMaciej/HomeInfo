#include "Inputs.h"

#include "config.h"

void Inputs::begin() {
  pinMode(PIN_BTN_NEXT, INPUT_PULLUP);
  pinMode(PIN_BTN_MODE, INPUT_PULLUP);
  pinMode(PIN_LED_STATUS, OUTPUT);
  digitalWrite(PIN_LED_STATUS, LOW);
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

void Inputs::loop() {
  if (readDebounced(PIN_BTN_NEXT, _btnNextStable, _btnNextLastChangeMs)) {
    _nextPressed = true;
  }

  if (readDebounced(PIN_BTN_MODE, _btnModeStable, _btnModeLastChangeMs)) {
    const uint32_t now = millis();
    if ((now - _lastModeTapMs) <= DOUBLE_TAP_WINDOW_MS) {
      _modeTapCount++;
      if (_modeTapCount >= 2) {
        _ntpResyncRequested = true;
        _modeTapCount = 0;
      }
    } else {
      _modeTapCount = 1;
    }
    _lastModeTapMs = now;
  }
}

bool Inputs::wasNextPressed() {
  if (!_nextPressed) {
    return false;
  }
  _nextPressed = false;
  return true;
}

bool Inputs::consumeNtpResyncRequest() {
  if (!_ntpResyncRequested) {
    return false;
  }
  _ntpResyncRequested = false;
  return true;
}

void Inputs::updateLed(bool wifiConnected, bool wifiConnecting,
                       bool sensorsHealthy) {
  if (wifiConnecting || !wifiConnected) {
    const uint32_t now = millis();
    if ((now - _ledLastToggleMs) >= LED_BLINK_FAST_MS) {
      _ledLastToggleMs = now;
      _ledState = !_ledState;
      digitalWrite(PIN_LED_STATUS, _ledState ? HIGH : LOW);
    }
    return;
  }

  if (!sensorsHealthy) {
    const uint32_t now = millis();
    if ((now - _ledLastToggleMs) >= LED_BLINK_SLOW_MS) {
      _ledLastToggleMs = now;
      _ledState = !_ledState;
      digitalWrite(PIN_LED_STATUS, _ledState ? HIGH : LOW);
    }
    return;
  }

  digitalWrite(PIN_LED_STATUS, HIGH);
}
