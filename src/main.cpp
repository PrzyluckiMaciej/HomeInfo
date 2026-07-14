#include <Arduino.h>

#include "Display.h"
#include "Inputs.h"
#include "Sensors.h"
#include "TimeService.h"
#include "WifiManager.h"
#include "config.h"

WifiManager wifi;
TimeService timeService;
Sensors sensors;
Inputs inputs;
DisplayManager display;

bool timeServiceStarted = false;

void printBootSummary() {
  Serial.println();
  Serial.println("=== HomeInfo Room Display ===");
  Serial.printf("Free heap: %u bytes\n", ESP.getFreeHeap());
  Serial.println("Pin map:");
  Serial.printf("  I2C SDA/SCL: %d/%d\n", PIN_I2C_SDA, PIN_I2C_SCL);
  Serial.printf("  DHT11: %d, DS18B20: %d\n", PIN_DHT, PIN_ONEWIRE);
  Serial.printf("  BTN prev/next: %d/%d, LED: %d\n", PIN_BTN_PREV, PIN_BTN_NEXT,
                PIN_LED_STATUS);
  Serial.println();
}

void setup() {
  Serial.begin(115200);
  delay(500);

  printBootSummary();

  inputs.begin();

  if (!display.begin()) {
    Serial.println("[Main] Display init failed — halting");
    while (true) {
      delay(1000);
    }
  }

  display.render(timeService, sensors, wifi);

  wifi.begin();
  if (wifi.isConnected()) {
    timeService.begin();
  } else {
    Serial.println("[Main] Starting without WiFi — time sync deferred");
  }

  sensors.begin();

  Serial.println("[Main] Setup complete");
}

void loop() {
  wifi.loop();

  if (wifi.isConnected() && !timeServiceStarted) {
    timeService.begin();
    timeServiceStarted = true;
  }
  timeService.loop();

  sensors.loop();
  inputs.loop();

  if (inputs.wasPrevPressed()) {
    display.prevScreen();
  }

  if (inputs.wasNextPressed()) {
    display.nextScreen();
  }

  if (inputs.consumeHoldRefresh()) {
    display.setRefreshing(true);
    display.render(timeService, sensors, wifi);

    sensors.readNow();
    display.render(timeService, sensors, wifi);

    if (wifi.isConnected()) {
      timeService.forceResync();
    } else {
      Serial.println("[Main] Hold refresh: skipped NTP (no WiFi)");
    }

    display.setRefreshing(false);
    display.requestRefresh();
  }

  inputs.updateLed(wifi.isConnected(), wifi.isConnecting(), sensors.isHealthy());

  display.render(timeService, sensors, wifi);
}
