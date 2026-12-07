# MicoGen ESP32 Sensor Node

Firmware for the ESP32 environmental-sensing node used in the **MicoGen** mushroom-farm project.

This repository contains a PlatformIO / Arduino firmware project for reading temperature, humidity, and soil-moisture sensors. Readings are shown on a 16×2 I²C LCD and written to the USB serial monitor.

> **Current firmware scope:** this version is a local sensor-reading prototype. The code currently in this repository does not implement Wi-Fi or MQTT publishing. The central hub and actuator communications are handled by the other MicoGen firmware projects.

## Features

- DHT11 temperature and humidity readings.
- DHT22 temperature and humidity readings.
- DS18B20 1-Wire temperature readings.
- Analog capacitive soil-moisture reading, converted to a calibrated 0–100% display value.
- 16×2 I²C LCD output.
- Serial diagnostic output at 115200 baud.
- Modular sensor code separated into individual source files.

## Hardware

| Component | ESP32 connection | Purpose |
|---|---:|---|
| DHT11 data | GPIO 4 | Temperature and humidity |
| DHT22 data | GPIO 2 | Temperature and humidity |
| DS18B20 data | GPIO 5 | Temperature over 1-Wire |
| Soil-moisture analog output | GPIO 36 (ADC) | Soil-moisture measurement |
| LCD SDA | GPIO 21 | I²C data |
| LCD SCL | GPIO 22 | I²C clock |

The LCD is configured in the firmware for I²C address **0x27** and a **16-column × 2-row** layout.

### Wiring notes

- Connect all module grounds to ESP32 GND.
- Power sensor modules according to their specifications and use a logic level suitable for the ESP32's 3.3 V GPIO.
- The DS18B20 1-Wire data line normally requires a pull-up resistor (commonly 4.7 kΩ) to 3.3 V.
- DHT breakout boards may already include a data pull-up. Check the module before adding another.
- Many I²C LCD backpacks are powered from 5 V and may pull SDA/SCL up to 5 V. ESP32 GPIOs are **not 5 V tolerant**. Ensure the I²C pull-ups are to 3.3 V or use a suitable bidirectional I²C level shifter.
- GPIO 36 is an input-only ESP32 ADC pin. Connect the soil sensor's analog output to this pin, not to a digital output.

The pin assignments above are taken from `src/pin_manager.cpp`. Check your exact ESP32 development-board pin labels before wiring.

## LCD layout

The main loop refreshes the display approximately every 3.5 seconds:

- **Row 1:** DHT22 temperature (°C) and relative humidity (%).
- **Row 2:** calibrated soil-moisture percentage and DS18B20 temperature (°C).

The DHT11 readings and raw soil ADC value are printed to Serial. The firmware also prints DS18B20 readings and sensor read errors to Serial.

## Soil-moisture calibration

The current calibration values are defined in `src/pin_manager.cpp`:

| Calibration point | Raw ADC value | Display value |
|---|---:|---:|
| Dry | 3070 | 0% |
| Wet | 2031 | 100% |

The firmware maps the raw ADC reading from the dry value to the wet value, then clamps the result to 0–100%.

These are project calibration values, not universal sensor constants. Recalibrate with your own sensor and soil/substrate. Record the raw ADC value when the probe is dry and when it is at the wet reference condition, then update `DRY_CALIBRATION_VALUE` and `WET_CALIBRATION_VALUE` in `src/pin_manager.cpp`.

## Project structure

```text
micogen-esp32_sensor_node/
├── include/
├── lib/
├── src/
│   ├── main.cpp              # Initialization, loop, LCD and serial output
│   ├── pin_manager.cpp       # GPIO assignments and sensor/LCD objects
│   ├── dht_data.cpp          # DHT11 and DHT22 initialization and readings
│   ├── ds18b20_sensor.cpp    # DS18B20 initialization and temperature reading
│   └── soil_moisture.cpp     # ADC reading and moisture calibration mapping
├── test/
├── platformio.ini            # PlatformIO board, framework and libraries
└── README.md
```

## Requirements

- ESP32 development board compatible with the PlatformIO `esp32dev` environment.
- PlatformIO Core or the PlatformIO IDE extension for Visual Studio Code.
- USB data cable and the relevant USB-to-serial driver for your board.

The project uses the Arduino framework and declares these dependencies in `platformio.ini`:

- 7Semi DS18B20
- ArduinoJson
- DallasTemperature
- OneWire
- Adafruit Unified Sensor
- Adafruit DHT sensor library
- LiquidCrystal_I2C

## Build, upload and monitor

Open this repository as a PlatformIO project.

Build:

```bash
pio run
```

Upload to the ESP32:

```bash
pio run -t upload
```

Open the serial monitor:

```bash
pio device monitor -b 115200
```

The current PlatformIO configuration sets `/dev/ttyUSB0` as the upload and monitor port. Change `upload_port` and `monitor_port` in `platformio.ini` when your ESP32 appears on a different port.

## Troubleshooting

- **No DHT readings:** verify the sensor type, data pin, common ground, power, and pull-up arrangement. DHT11 and DHT22 are configured on different GPIOs.
- **DS18B20 reports a read failure:** check the 1-Wire data connection, 3.3 V pull-up, sensor power, and ground.
- **LCD remains blank:** verify SDA/SCL wiring, the 0x27 I²C address, contrast adjustment, and safe I²C logic levels.
- **Soil percentage seems wrong:** inspect the raw ADC value in Serial and recalibrate the dry/wet references for your probe and growing medium.

## MicoGen system context

This is the sensor-acquisition firmware component of the wider MicoGen mushroom-farm system. The other public firmware repositories are:

- [micogen-brain_esp32_cam](https://github.com/praveensaummya/micogen-brain_esp32_cam) — ESP32 farm hub, MQTT broker, data processing and storage.
- [micogen-swor_esp8266](https://github.com/praveensaummya/micogen-swor_esp8266) — ESP8266 relay and fan actuator controller.

The wider system combines environmental sensing, local embedded control, farm monitoring, and operator-facing software. This repository documents the current standalone sensor-node firmware; its network integration should be documented here when that implementation is added.

---

**Project:** MicoGen  
**Firmware platform:** PlatformIO · ESP32 · Arduino framework
