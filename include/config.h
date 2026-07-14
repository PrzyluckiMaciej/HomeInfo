#pragma once

#include <stdint.h>

// GPIO pins
// Main side (I2C, sensors, buttons, LED): GPIO 21/22 side
#define PIN_I2C_SDA 21
#define PIN_I2C_SCL 22
#define PIN_DHT 4
#define PIN_ONEWIRE 5
#define PIN_BTN_NEXT 23
#define PIN_BTN_MODE 17
#define PIN_LED_STATUS 16
// VIN side (opposite row): PIR VCC + OUT on same side for easier wiring
#define PIN_PIR 34

// OLED
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_I2C_ADDR 0x3C
#define OLED_RESET -1

// Timing (ms)
#define SENSOR_INTERVAL 30000
#define DISPLAY_REFRESH 1000
#define PIR_IDLE_TIMEOUT 120000
#define WIFI_CONNECT_TIMEOUT 15000
#define WIFI_RECONNECT_INTERVAL 30000
#define NTP_RESYNC_INTERVAL 3600000
#define BUTTON_DEBOUNCE_MS 50
#define LED_BLINK_FAST_MS 200
#define LED_BLINK_SLOW_MS 800

// Timezone: Europe/Warsaw (CET/CEST with automatic DST)
#define TZ_INFO "CET-1CEST,M3.5.0,M10.5.0/3"

// NTP servers
#define NTP_SERVER_PRIMARY "pool.ntp.org"
#define NTP_SERVER_SECONDARY "time.google.com"

// Double-tap window for NTP force resync (Button 2)
#define DOUBLE_TAP_WINDOW_MS 400
