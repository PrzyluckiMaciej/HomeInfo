#include "Sensors.h"

#include "config.h"

Sensors::Sensors()
    : _dht(PIN_DHT, DHT11), _oneWire(PIN_ONEWIRE), _dallas(&_oneWire) {}

bool Sensors::begin() {
  _dht.begin();
  _dallas.begin();
  _deviceCount = _dallas.getDeviceCount();

  Serial.printf("[Sensors] DS18B20 devices found: %d\n", _deviceCount);
  if (_deviceCount == 0) {
    Serial.println("[Sensors] WARNING: No DS18B20 detected on OneWire bus");
  }

  readSensors();
  return true;
}

void Sensors::logReadings() const {
  Serial.print("[Sensors] DS18B20: ");
  if (_tempValid) {
    Serial.printf("%.1f C", _temperatureC);
  } else {
    Serial.print("FAIL");
  }

  Serial.print(" | DHT11: ");
  if (_humidityValid) {
    Serial.printf("%.0f%% RH", _humidityPct);
  } else {
    Serial.print("humidity FAIL");
  }

  if (!isnan(_dhtTemperatureC)) {
    Serial.printf(", %.1f C", _dhtTemperatureC);
  }

  Serial.println();
}

void Sensors::readSensors() {
  if (_deviceCount > 0) {
    _dallas.requestTemperatures();
    const float temp = _dallas.getTempCByIndex(0);
    if (temp != DEVICE_DISCONNECTED_C && temp > -100.0f && temp < 125.0f) {
      _temperatureC = temp;
      _tempValid = true;
    } else {
      _tempValid = false;
      Serial.println("[Sensors] DS18B20 read failed");
    }
  } else {
    _tempValid = false;
  }

  const float humidity = _dht.readHumidity();
  const float dhtTemp = _dht.readTemperature();

  if (!isnan(humidity) && humidity >= 0.0f && humidity <= 100.0f) {
    _humidityPct = humidity;
    _humidityValid = true;
  } else {
    _humidityValid = false;
    Serial.println("[Sensors] DHT11 humidity read failed");
  }

  if (!isnan(dhtTemp)) {
    _dhtTemperatureC = dhtTemp;
  }

  _lastReadMs = millis();
  logReadings();
}

void Sensors::loop() {
  const uint32_t now = millis();
  if ((now - _lastReadMs) >= SENSOR_INTERVAL) {
    readSensors();
  }
}

void Sensors::readNow() {
  Serial.println("[Sensors] Manual read requested");
  readSensors();
}

float Sensors::temperatureC() const { return _temperatureC; }
float Sensors::humidityPct() const { return _humidityPct; }
float Sensors::dhtTemperatureC() const { return _dhtTemperatureC; }
bool Sensors::tempValid() const { return _tempValid; }
bool Sensors::humidityValid() const { return _humidityValid; }
bool Sensors::isHealthy() const { return _tempValid && _humidityValid; }
int Sensors::deviceCount() const { return _deviceCount; }

uint32_t Sensors::lastReadAgeMs() const {
  if (_lastReadMs == 0) {
    return 0;
  }
  return millis() - _lastReadMs;
}
