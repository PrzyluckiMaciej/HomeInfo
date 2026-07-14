#pragma once

#include <Arduino.h>
#include <DHT.h>
#include <DallasTemperature.h>
#include <OneWire.h>

class Sensors {
public:
  Sensors();

  bool begin();
  void loop();

  float temperatureC() const;
  float humidityPct() const;
  float dhtTemperatureC() const;
  bool tempValid() const;
  bool humidityValid() const;
  bool isHealthy() const;
  uint32_t lastReadAgeMs() const;
  int deviceCount() const;
  void readNow();

private:
  DHT _dht;
  OneWire _oneWire;
  DallasTemperature _dallas;

  float _temperatureC = NAN;
  float _humidityPct = NAN;
  float _dhtTemperatureC = NAN;
  bool _tempValid = false;
  bool _humidityValid = false;
  int _deviceCount = 0;
  uint32_t _lastReadMs = 0;

  void readSensors();
  void logReadings() const;
};
