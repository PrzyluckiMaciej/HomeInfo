#pragma once

#include <Arduino.h>
#include <WiFi.h>

class WifiManager {
public:
  void begin();
  void loop();

  bool isConnected() const;
  bool isConnecting() const;
  int8_t rssi() const;
  String localIp() const;

private:
  bool _connecting = false;
  uint32_t _lastReconnectAttempt = 0;

  void connect();
};
