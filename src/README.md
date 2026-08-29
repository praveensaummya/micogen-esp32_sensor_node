# Mushroom Farm Sensor Node — Source Code Structure

The `src/` tree is organized into narrow topic folders (same convention as
`brain_esp32_cam`). Headers live in `include/`; only implementations live here.

```
src/
├── main.cpp                       # Entry point - setup() and loop() orchestration
├── communication/                 # Everything that talks
│   ├── mqtt_client_pico.cpp      # PicoMQTT client: connect, publish sensors/data
│   ├── mqtt_debug.cpp            # MQTT connection statistics & diagnostics
│   ├── debug.cpp                 # Serial debug UI / status output (Debug::)
│   └── device_fingerprint.cpp    # Device identity helper
├── sensors/                       # Sensor drivers + their global instances
│   ├── dht_data.cpp              # AHT21 + DHT22 readings (DhtData)
│   ├── ds18b20_sensor.cpp        # DS18B20 1-Wire temperature
│   ├── ldr_sensor.cpp            # LDR light level (ADC1 GPIO32)
│   ├── soil_moisture.cpp         # Soil moisture (ADC)
│   └── globals.cpp               # Global sensor object instances (aht20, dht22, lcd, ...)
└── processing/                    # Data assembly & payload formatting
    ├── sensor_data.cpp           # Aggregates readings into sensor_data_t
    └── data_payload.cpp          # Legacy payload helper (superseded, kept for reference)
```

## Include Paths

Configured in `platformio.ini`:
- `include/` — all project headers (config, secrets, mqtt_config, sensor_data, ...)
- `src/communication/`, `src/sensors/`, `src/processing/`

## Conventions

- **Wi-Fi ownership**: this node is a pure Wi-Fi STA client of the brain's farm AP
  (`MushroomFarm_AP`) — credentials come from the gitignored `include/secrets.h`.
- **Time**: NTP via `configTime()` (set in `main.cpp::setup()`), so `sensors/data`
  timestamps are real epoch seconds; uptime-seconds is the documented fallback.
