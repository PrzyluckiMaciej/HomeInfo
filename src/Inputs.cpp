#include "Inputs.h"

#include "config.h"

void Inputs::begin() {
  pinMode(PIN_BTN_PREV, INPUT_PULLUP);
  pinMode(PIN_BTN_NEXT, INPUT_PULLUP);
  pinMode(PIN_LED_STATUS, OUTPUT);
  digitalWrite(PIN_LED_STATUS, LOW);
}

void Inputs::updateButton(uint8_t pin, bool &stable, uint32_t &lastChangeMs,
                          uint32_t &pressStartMs, bool &holdFired,
                          bool &tapPending) {
  const bool reading = digitalRead(pin) == LOW;
  const uint32_t now = millis();

  if (reading != stable) {
    if ((now - lastChangeMs) >= BUTTON_DEBOUNCE_MS) {
      const bool wasPressed = stable;
      stable = reading;
      lastChangeMs = now;

      if (!wasPressed && stable) {
        pressStartMs = now;
        holdFired = false;
      } else if (wasPressed && !stable) {
        if (!holdFired && (now - pressStartMs) < BUTTON_HOLD_MS) {
          tapPending = true;
        }
      }
    }
    return;
  }

  lastChangeMs = now;

  if (!stable || holdFired) {
    return;
  }

  if ((now - pressStartMs) >= BUTTON_HOLD_MS) {
    holdFired = true;
    _holdRefresh = true;
    Serial.println("[Inputs] Button held — refresh requested");
  }
}

void Inputs::loop() {
  updateButton(PIN_BTN_PREV, _btnPrevStable, _btnPrevLastChangeMs,
               _btnPrevPressStartMs, _btnPrevHoldFired, _prevTap);
  updateButton(PIN_BTN_NEXT, _btnNextStable, _btnNextLastChangeMs,
               _btnNextPressStartMs, _btnNextHoldFired, _nextTap);
}

bool Inputs::wasPrevPressed() {
  if (!_prevTap) {
    return false;
  }
  _prevTap = false;
  return true;
}

bool Inputs::wasNextPressed() {
  if (!_nextTap) {
    return false;
  }
  _nextTap = false;
  return true;
}

bool Inputs::consumeHoldRefresh() {
  if (!_holdRefresh) {
    return false;
  }
  _holdRefresh = false;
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
