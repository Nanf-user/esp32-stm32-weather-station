# ESP32 + STM32 Desktop Weather Station

A dual-MCU IoT desktop weather station. ESP32 fetches real-time weather data via WiFi and sends it to STM32F407 over UART. STM32 drives a ST7789 LCD (240×320) to display weather info with color-coded temperature and real-time WiFi status.

## System Architecture

```
  Amap Weather API          NTP (aliyun.com)
        │                        │
        ▼                        ▼
  ┌─────────────────────────────────────┐
  │           ESP32 DevKit              │
  │  • WiFi (802.11 b/g/n)             │
  │  • HTTP Client (HTTPS)             │
  │  • ArduinoJson v7                  │
  │  • NTP time sync (UTC+8)           │
  │                                     │
  │  Modules: wifi_manager / weather   │
  │           _client / ntp_client     │
  │           / uart_protocol          │
  └──────────────┬──────────────────────┘
                 │ UART 9600 8N1
                 │ Custom JSON Protocol
                 │ GPIO16/17 ↔ PA3/PA2
                 ▼
  ┌─────────────────────────────────────┐
  │       STM32F407ZG (168 MHz)         │
  │  • LVGL v9 (display framework)     │
  │  • ST7789 SPI LCD (240×320)        │
  │  • W25Q64 8MB SPI Flash            │
  │  • USART2 interrupt-driven RX      │
  │  • JSON packet parser              │
  │  • ESP32 timeout detection (30s)   │
  └──────────────┬──────────────────────┘
                 │ SPI @ 10.5 MHz
                 ▼
  ┌─────────────────────────────────────┐
  │    ST7789 LCD (240×320 RGB565)      │
  │  • Weather info display             │
  │  • Temperature color coding         │
  │  • WiFi status (real-time)          │
  └─────────────────────────────────────┘
```

## Communication Protocol

Custom JSON protocol over UART (9600 baud, 8N1):

**ESP32 → STM32 (Weather Data):**
```json
{"t":"w","city":"Nanchong","tmp":28,"wth":"Cloudy","hum":65,"time":"2026-06-03 14:30","rssi":-45,"wifi":1}
```

**ESP32 → STM32 (Status, every 10s):**
```json
{"t":"s","wifi":1,"ip":"192.168.1.100","uptime":3600,"fw":"1.0.0"}
```

**STM32 → ESP32 (Command):**
```json
{"cmd":"fetch"}
```

## Features

- [x] Real-time weather data via Amap (高德) API
- [x] NTP time synchronization (aliyun NTP, UTC+8)
- [x] Modular ESP32 code (wifi / weather / ntp / uart modules)
- [x] JSON protocol with type identification
- [x] Real-time WiFi connection status on LCD
- [x] ESP32 online/offline detection (30s timeout)
- [x] Temperature color coding (Red ≥30°C, Blue ≤10°C)
- [x] Chinese → English weather translation
- [x] LVGL v9 integration (display framework ready for multi-page GUI)
- [x] W25Q64 8MB SPI flash storage
- [x] Backward compatible with legacy pipe-delimited protocol

## Hardware

| Component | Model | Interface |
|-----------|-------|-----------|
| WiFi MCU | ESP32 DevKit | — |
| Main MCU | STM32F407ZG (Cortex-M4F) | — |
| Display | ST7789 240×320 | SPI1 (PA5/PA6/PA7) |
| External Flash | W25Q64 8MB | SPI2 (PB13/PC2/PC3) |
| UART (ESP32↔STM32) | — | GPIO16/17 ↔ PA3/PA2 |

## Project Structure

```
esp32-stm32-weather-station/
├── README.md
├── docs/
│   └── PROJECT.md              # Original project doc (Chinese)
├── tools/
│   └── send_image.py           # PC tool: upload images to W25Q64
├── esp32/                      # ESP32 PlatformIO project
│   ├── platformio.ini
│   └── src/
│       ├── main.cpp            # Entry point
│       ├── config.h            # Non-sensitive config
│       ├── secrets.example.h   # Credentials template
│       ├── wifi_manager.*      # WiFi connection / events
│       ├── weather_client.*    # Amap API + JSON parse
│       ├── ntp_client.*        # NTP time sync
│       └── uart_protocol.*     # Serial JSON protocol
└── stm32/                      # STM32 Keil MDK project
    ├── USER/                   # Application (main.c, ...)
    ├── HARDWARE/               # LCD, W25Q64, LVGL port, weather
    ├── SYSTEM/                 # delay, sys, usart, usart2
    ├── CORE/                   # CMSIS startup
    └── FWLIB/                  # STM32F4xx StdPeriph Library
```

## Build & Flash

### ESP32
```bash
cd esp32
# Copy secrets.example.h → secrets.h and fill in credentials
pio run -t upload
pio device monitor
```

### STM32
Open `stm32/USER/Template.uvprojx` in Keil MDK-ARM v5.
Build (F7) → Download (F8).

### Wiring (ESP32 ↔ STM32)
```
ESP32 GPIO16 (TX2)  ────  STM32 PA3 (USART2 RX)
ESP32 GPIO17 (RX2)  ────  STM32 PA2 (USART2 TX)
ESP32 GND           ────  STM32 GND
```

## Tech Stack

`C` `C++` `Arduino` `PlatformIO` `ESP32` `STM32F4` `LVGL` `SPI Flash` `JSON` `UART` `Keil MDK` `FreeRTOS`

## License

MIT License — see source files for details.

---

> Built as an embedded/IoT portfolio project demonstrating dual-MCU architecture, custom communication protocol design, and real-time data visualization.