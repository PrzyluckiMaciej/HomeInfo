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
  Serial.printf("  PIR: %d, BTN: %d/%d, LED: %d\n", PIN_PIR, PIN_BTN_NEXT,
                PIN_BTN_MODE, PIN_LED_STATUS);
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

  display.render(timeService, sensors, wifi, inputs);

  wifi.begin();
  if (wifi.isConnected()) {
    timeService.begin();
  } else {
    Serial.println("[Main] Starting without WiFi — time sync deferred");
  }

  sensors.begin();

  display.wake();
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

  if (inputs.shouldWakeDisplay()) {
    display.wake();
  } else if (inputs.shouldSleepDisplay()) {
    display.sleep();
  }

  if (inputs.wasNextPressed()) {
    display.nextScreen();
  }

  if (inputs.wasModePressed()) {
    inputs.toggleAutoSleep();
  }

  if (inputs.consumeNtpResyncRequest() && wifi.isConnected()) {
    timeService.forceResync();
  }

  inputs.updateLed(wifi.isConnected(), wifi.isConnecting(), sensors.isHealthy(),
                 display.isAwake());

  if (display.isAwake()) {
    display.render(timeService, sensors, wifi, inputs);
  }
}
