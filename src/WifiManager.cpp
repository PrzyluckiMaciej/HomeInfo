#include "WifiManager.h"

#include <esp_wifi.h>

#include "config.h"
#include "wifi_credentials.h"

void WifiManager::begin() {
  WiFi.persistent(false);
  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  WiFi.setSleep(false);

  esp_wifi_set_ps(WIFI_PS_NONE);

  connect();
}

void WifiManager::connect() {
  Serial.printf("[WiFi] Connecting to %s", WIFI_SSID);
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  _connecting = true;

  const uint32_t start = millis();
  while (WiFi.status() != WL_CONNECTED &&
         (millis() - start) < WIFI_CONNECT_TIMEOUT) {
    delay(250);
    Serial.print('.');
  }
  Serial.println();

  _connecting = false;
  _lastReconnectAttempt = millis();

  if (WiFi.status() == WL_CONNECTED) {
    Serial.printf("[WiFi] Connected, IP: %s, RSSI: %d dBm\n",
                  WiFi.localIP().toString().c_str(), WiFi.RSSI());
  } else {
    Serial.println("[WiFi] Connection timed out — will retry in background");
  }
}

void WifiManager::loop() {
  if (WiFi.status() == WL_CONNECTED) {
    _connecting = false;
    return;
  }

  const uint32_t now = millis();
  if ((now - _lastReconnectAttempt) < WIFI_RECONNECT_INTERVAL) {
    return;
  }

  _lastReconnectAttempt = now;
  _connecting = true;
  Serial.println("[WiFi] Connection lost, reconnecting...");

  WiFi.disconnect(false);
  delay(100);
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  _connecting = false;
}

bool WifiManager::isConnected() const {
  return WiFi.status() == WL_CONNECTED;
}

bool WifiManager::isConnecting() const { return _connecting; }

int8_t WifiManager::rssi() const {
  return isConnected() ? WiFi.RSSI() : 0;
}

String WifiManager::localIp() const {
  return isConnected() ? WiFi.localIP().toString() : String("---");
}
