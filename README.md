# FES-Slug

ESP32 wireless sensor expansion module for the FES environmental monitoring system.

## Overview

The FES-Slug is an ESP32-based wireless module that extends the I/O capabilities of the FES-Box system. It communicates with the FES-Host via ESP-NOW protocol, providing:

- **4 ADC Inputs** - Analog sensor inputs (0-3.3V)
- **2 Digital Inputs** - Digital sensor inputs with pull-up
- **Wireless Communication** - ESP-NOW for reliable, low-latency data transfer

## Hardware Requirements

- ESP-WROOM-32 or ESP32 DevKit
- Environmental sensors (temperature, humidity, etc.)
- Power supply (USB or battery)

## Pin Configuration

| Function | GPIO | Notes |
|----------|------|-------|
| ADC Sensor 1 | 34 | 0-3.3V input |
| ADC Sensor 2 | 35 | 0-3.3V input |
| ADC Sensor 3 | 32 | 0-3.3V input |
| ADC Sensor 4 | 33 | 0-3.3V input |
| Digital 1 | 25 | Internal pull-up |
| Digital 2 | 26 | Internal pull-up |
| LED | 2 | Built-in LED |

## ESP-NOW Protocol

The FES-Slug sends JSON-formatted data to the FES-Host every second:

```json
{
  "slug_id": 1,
  "timestamp": 123456,
  "sensors": [1.65, 2.10, 0.82, 1.23],
  "digitals": [true, false]
}
```

### Features

- **Auto-discovery** - Broadcasts until it receives a response from FES-Host
- **Direct pairing** - After discovery, communicates directly with host
- **Range** - Up to 200m line-of-sight
- **Low latency** - ~1ms transmission time

## LED Indicators

- **Fast blink** (500ms) - Connected to host, sending data
- **Slow blink** (1s) - Not connected, searching for host

## Configuration

Edit `include/config.h` to change:

- `SLUG_ID` - Unique identifier for this slug (1-255)
- `SENSOR_READ_INTERVAL_MS` - Sensor reading interval
- `ESPNOW_SEND_INTERVAL_MS` - Data transmission interval

## Building

Using PlatformIO:

```bash
# Build
pio run

# Upload
pio run --target upload

# Monitor serial
pio device monitor
```

## Use Cases

- **Remote temperature/humidity monitoring**
- **Soil moisture sensors**
- **Water level sensors**
- **Expanding I/O for distant instruments**

## License

Proprietary - Frady Environmental Solutions
