#pragma once

#include <stdint.h>

// GPIO pins (GPIO 21/22 side)
#define PIN_I2C_SDA 21
#define PIN_I2C_SCL 22
#define PIN_DHT 4
#define PIN_ONEWIRE 5
#define PIN_BTN_PREV 23
#define PIN_BTN_NEXT 17
#define PIN_LED_STATUS 16

// Layout
#define NAVBAR_HEIGHT 12
#define CONTENT_TOP 14

// OLED
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_I2C_ADDR 0x3C
#define OLED_RESET -1

// Timing (ms)
#define SENSOR_INTERVAL 30000
#define DISPLAY_REFRESH 1000
#define WIFI_CONNECT_TIMEOUT 15000
#define WIFI_RECONNECT_INTERVAL 30000
#define NTP_RESYNC_INTERVAL 3600000
#define BUTTON_DEBOUNCE_MS 50
#define BUTTON_HOLD_MS 800
#define REFRESH_WIPE_STEPS 14
#define REFRESH_WIPE_FRAME_MS 5
#define LED_BLINK_FAST_MS 200
#define LED_BLINK_SLOW_MS 800

// Timezone: Europe/Warsaw (CET/CEST with automatic DST)
#define TZ_INFO "CET-1CEST,M3.5.0,M10.5.0/3"

// NTP servers
#define NTP_SERVER_PRIMARY "pool.ntp.org"
#define NTP_SERVER_SECONDARY "time.google.com"
