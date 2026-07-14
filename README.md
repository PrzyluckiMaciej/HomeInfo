# HomeInfo

ESP32-based room information display. Shows the current time, indoor climate, and system status on a 128×64 SH1106 OLED screen.

## Features

- **Time screen** — clock and date synced over NTP (Europe/Warsaw timezone with automatic DST)
- **Climate screen** — temperature from DS18B20, humidity from DHT11
- **Status screen** — IP address, WiFi signal, sensor freshness, uptime
- **Navigation** — two buttons cycle between screens
- **Manual refresh** — hold either button to re-read sensors and force an NTP resync (with a wipe animation)
- **Status LED** — blink patterns for WiFi and sensor health

## Hardware

| Component | Connection |
|-----------|------------|
| ESP32 dev board | — |
| SH1106 OLED (128×64, I2C) | SDA → GPIO 21, SCL → GPIO 22 |
| DHT11 | GPIO 4 |
| DS18B20 (OneWire) | GPIO 5 |
| Button "Previous" | GPIO 23 (active low) |
| Button "Next" | GPIO 17 (active low) |
| Status LED | GPIO 16 |

Temperature is read from the DS18B20. The DHT11 provides humidity (and a secondary temperature reading used for diagnostics).

Pin assignments and timing constants are defined in `include/config.h`.

## Prerequisites

- [PlatformIO](https://platformio.org/) (CLI or VS Code / Cursor extension)
- USB cable for flashing and serial monitor (115200 baud)

## Setup

1. Clone the repository.

2. Create WiFi credentials (this file is gitignored):

   ```bash
   cp wifi_credentials.h.example src/wifi_credentials.h
   ```

   Edit `src/wifi_credentials.h` and set your network SSID and password:

   ```cpp
   #define WIFI_SSID "YourNetwork"
   #define WIFI_PASS "YourPassword"
   ```

3. Build and upload:

   ```bash
   pio run -t upload
   ```

4. Open the serial monitor to see boot diagnostics:

   ```bash
   pio device monitor
   ```

### VS Code / Cursor tasks

The project includes tasks in `.vscode/tasks.json`:

- **PlatformIO: Build** (default build task)
- **PlatformIO: Upload**
- **PlatformIO: Monitor**
- **PlatformIO: Upload and Monitor**

## Usage

| Action | Result |
|--------|--------|
| Short press **Previous** / **Next** | Switch to the previous / next screen |
| Hold either button (~800 ms) | Refresh sensors and resync time (if WiFi is connected) |

Screens cycle in order: **Time → Climate → Status → Time → …**

The navbar shows a filled circle when WiFi is connected, or an empty circle when offline.

## Project structure

```
HomeInfo/
├── include/config.h       Pin map, timing, timezone, NTP servers
├── src/
│   ├── main.cpp           Setup and main loop
│   ├── Display.cpp/h      OLED rendering and screen management
│   ├── Sensors.cpp/h      DHT11 and DS18B20 readings
│   ├── TimeService.cpp/h  NTP sync and time formatting
│   ├── WifiManager.cpp/h  WiFi connect and reconnect
│   ├── Inputs.cpp/h       Buttons, debounce, and status LED
│   └── wifi_credentials.h WiFi credentials (not in repo)
├── platformio.ini         Board and library dependencies
└── scripts/               Post-build helpers (compile_commands for clangd)
```

## Configuration

Key values in `include/config.h`:

| Setting | Default | Description |
|---------|---------|-------------|
| `SENSOR_INTERVAL` | 30 s | How often sensors are polled |
| `DISPLAY_REFRESH` | 1 s | Clock screen refresh rate |
| `WIFI_CONNECT_TIMEOUT` | 15 s | Initial WiFi connection timeout |
| `TZ_INFO` | Europe/Warsaw | Timezone with DST rules |
| `NTP_SERVER_PRIMARY` | pool.ntp.org | Primary NTP server |
