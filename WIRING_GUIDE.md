# Multi-Sensor Farm Monitoring System Wiring Guide for ESP32

## Overview
This guide explains how to wire the complete multi-sensor farm monitoring system to an ESP32 development board. The system includes temperature, humidity, air quality, soil moisture monitoring, and ESP-NOW peer-to-peer communication.

## Hardware Components

### Sensors
- **AHT21 (AHT20)** - Primary temperature and humidity sensor (I2C)
- **DHT22** - Secondary temperature and humidity sensor (GPIO) for comparison
- **DS18B20** - Waterproof temperature sensor (OneWire)
- **ENS160** - Air quality sensor for TVOC, eCO2, and AQI (I2C)
- **Soil Moisture** - Analog soil moisture sensor
- **LCD Display** - 16x2 I2C display for local status

### Communication
- **ESP-NOW** - Peer-to-peer wireless communication (built-in, no additional wiring)

## Complete Wiring Guide

### I2C Bus (Shared Between Multiple Devices)
All I2C devices share the same SDA/SCL lines:

| Component Pin | ESP32 Pin | Wire Color | Notes |
|---------------|-----------|------------|-------|
| **SDA** | GPIO 21 | Blue | I2C Data line (shared) |
| **SCL** | GPIO 22 | Yellow | I2C Clock line (shared) |
| **VCC/3V3** | 3.3V | Red | Power for all I2C devices |
| **GND** | GND | Black | Common ground |

### I2C Device Addresses
- **AHT21 (AHT20)**: Uses default I2C address (auto-detected)
- **ENS160**: 0x52 (primary) or 0x53 (secondary) - supports dual address
- **LCD Display**: 0x27 (default)

### Individual Sensor Connections

#### AHT21 (AHT20) Temperature & Humidity Sensor
| AHT21 Pin | ESP32 Pin | Wire Color | Notes |
|-----------|-----------|------------|-------|
| VCC | 3.3V | Red | Power supply |
| GND | GND | Black | Ground |
| SDA | GPIO 21 | Blue | I2C Data (shared bus) |
| SCL | GPIO 22 | Yellow | I2C Clock (shared bus) |

#### ENS160 Air Quality Sensor
| ENS160 Pin | ESP32 Pin | Wire Color | Notes |
|------------|-----------|------------|-------|
| VCC | 3.3V | Red | Power supply |
| GND | GND | Black | Ground |
| SDA | GPIO 21 | Blue | I2C Data (shared bus) |
| SCL | GPIO 22 | Yellow | I2C Clock (shared bus) |
| ADD | GND | Green | Address selection (0x52) |
| 3V3 | Not Connected | - | Alternative power (not used) |
| CS | Not Connected | - | SPI mode (not used) |
| NT | Not Connected | - | Interrupt (optional) |

#### LCD Display (16x2 I2C)
| LCD Pin | ESP32 Pin | Wire Color | Notes |
|---------|-----------|------------|-------|
| VCC | 3.3V | Red | Power supply |
| GND | GND | Black | Ground |
| SDA | GPIO 21 | Blue | I2C Data (shared bus) |
| SCL | GPIO 22 | Yellow | I2C Clock (shared bus) |

#### DHT22 Temperature & Humidity Sensor
| DHT22 Pin | ESP32 Pin | Wire Color | Notes |
|-----------|-----------|------------|-------|
| VCC | 3.3V | Red | Power supply |
| GND | GND | Black | Ground |
| DATA | GPIO 4 | Purple | Digital data pin |

#### DS18B20 Waterproof Temperature Sensor
| DS18B20 Pin | ESP32 Pin | Wire Color | Notes |
|-------------|-----------|------------|-------|
| VCC | 3.3V | Red | Power supply |
| GND | GND | Black | Ground |
| DATA | GPIO 32 | Orange | OneWire data pin |
| **4.7kΩ Pull-up** | Between VCC and DATA | - | Required for OneWire communication |

#### Soil Moisture Sensor
| Sensor Pin | ESP32 Pin | Wire Color | Notes |
|------------|-----------|------------|-------|
| VCC | 3.3V | Red | Power supply |
| GND | GND | Black | Ground |
| AOUT (Analog) | GPIO 33 | Brown | Analog output (raw ADC 0-4095) |

## PicoMQTT Communication Setup

### No Additional Wiring Required
Communication with the brain hub runs over MQTT (PicoMQTT) on the brain's Wi-Fi softAP. No additional connections are needed.

### Configuration Requirements
1. **Brain hub (ESP32-CAM)**: hosts the farm softAP (`MushroomFarm_AP`) and the MQTT broker at `192.168.4.1:1883`
2. **Credentials**: set `MQTT_BROKER_SSID`/`MQTT_BROKER_PASSWORD` and `MQTT_USERNAME`/`MQTT_PASSWORD` in `include/secrets.h` (copy from `secrets_template.h`) - they must match the brain's values
3. **Topics**: sensor data is published to `mushroom_farm/sensors/data`; heartbeat to `mushroom_farm/sensors/status`

## Complete Connection Summary

### Power Distribution
```
3.3V (ESP32) → AHT21 VCC, ENS160 VCC, LCD VCC, DHT22 VCC, DS18B20 VCC, Soil Sensor VCC
GND (ESP32) → AHT21 GND, ENS160 GND, LCD GND, DHT22 GND, DS18B20 GND, Soil Sensor GND
```

### I2C Bus (Shared)
```
GPIO 21 (ESP32) → AHT21 SDA, ENS160 SDA, LCD SDA
GPIO 22 (ESP32) → AHT21 SCL, ENS160 SCL, LCD SCL
```

### Individual GPIO Pins
```
GPIO 4  (ESP32) → DHT22 DATA
GPIO 32 (ESP32) → DS18B20 DATA (with 4.7kΩ pull-up to 3.3V)
GPIO 33 (ESP32) → Soil Moisture Sensor AOUT
```

## Multi-Device I2C Bus Notes

### How I2C Sharing Works
- Multiple I2C devices share the same SDA and SCL lines
- Each device has a unique I2C address
- ESP32 acts as the master, communicating with each device individually
- No additional circuitry needed for basic setups

### I2C Address Configuration
- **AHT21**: Auto-detects address (typically 0x38)
- **ENS160**: 
  - ADD pin to GND → Address 0x52 (default)
  - ADD pin to 3.3V → Address 0x53
- **LCD**: Default address 0x27

### Troubleshooting I2C Conflicts
- Ensure no two devices have the same I2C address
- Check power connections for all I2C devices
- Verify SDA/SCL connections are secure
- Use I2C scanner code to detect all devices:
```cpp
#include <Wire.h>
void setup() {
  Wire.begin();
  Serial.begin(115200);
  Serial.println("I2C Scanner");
}
void loop() {
  byte error, address;
  int nDevices;
  Serial.println("Scanning...");
  nDevices = 0;
  for(address = 1; address < 127; address++) {
    Wire.beginTransmission(address);
    error = Wire.endTransmission();
    if (error == 0) {
      Serial.print("I2C device found at address 0x");
      if (address<16) Serial.print("0");
      Serial.println(address,HEX);
      nDevices++;
    }
  }
  delay(5000);
}
```

## Physical Setup Recommendations

### Breadboard Layout
1. **Power Rails**: Use ESP32 3.3V and GND pins to power the positive and negative rails
2. **I2C Devices**: Place near each other on the breadboard for easy SDA/SCL sharing
3. **GPIO Sensors**: DHT22, DS18B20, and soil sensor can be placed separately
4. **Sensor Placement**: 
   - DHT22 and AHT21: Indoor environment monitoring
   - DS18B20: Water or outdoor monitoring
   - Soil moisture: In soil or growing medium
   - ENS160: Air quality monitoring

### Cable Management
- **Jumper Wires**: Use different colors for power (red), ground (black), data (blue/other)
- **Sensor Cables**: DS18B20 has longer cable - plan routing carefully
- **Strain Relief**: Secure all connections to prevent loose wires

## Calibration Settings

### Soil Moisture Sensor (v2)
The Soil Moisture v2 sensor is read as a **raw ADC value** (0–4095 on the ESP32 12-bit ADC) — no calibration values are needed in `config.h`. Lower raw value = drier soil, higher raw value = wetter soil (0 = dry soil, 1023 = saturated soil on the 10-bit scale).

Interpretation (printed automatically in the serial output via `interpretSoilMoisture()`):
- **0–200**: Dry soil; time to water
- **200–400**: Soil is moderately moist
- **400–600**: Soil is moist; no need to water
- **600–800**: Soil is quite wet
- **800–1023**: Soil is saturated; no more watering required

### PicoMQTT Configuration
Credentials live in the gitignored `include/secrets.h` (copy from `secrets_template.h`): farm AP SSID/password and MQTT username/password. The broker address `192.168.4.1:1883` is set in `include/mqtt_config.h`.

## Code Configuration Verification

The code is configured to use:
- **I2C SDA**: GPIO 21
- **I2C SCL**: GPIO 22
- **DHT22**: GPIO 4
- **DS18B20**: GPIO 32 (OneWire)
- **Soil Moisture**: GPIO 33 (ADC1, raw 0-4095)
- **LDR**: GPIO 34 (Analog) + GPIO 26 (Digital)
- **LCD Address**: 0x27
- **ENS160 Addresses**: 0x52 and 0x53 (dual support)
- **PicoMQTT**: via the brain's softAP (192.168.4.1:1883)

## System Testing

### After Wiring Complete
1. **Upload Code**: Upload the complete system code to ESP32
2. **Serial Monitor**: Open Serial Monitor at 115200 baud
3. **Check Initialization**: Look for successful initialization messages:
   - ✅ AHT21 initialization success
   - ✅ ENS160 found and started
   - ✅ System Ready
4. **Test MQTT**: Check the LCD shows "M:OK" and the serial monitor shows "MQTT:OK"
5. **Verify Readings**: All sensors should show valid readings on LCD and Serial Monitor

### Expected Output
```
🌡️  AHT21: T:25.2°C H:65% ✅
🌡️  DHT22: T:24.8°C H:66% ✅
📊 ENS160: TVOC:120 eCO2:800 AQI:2 ✅
🌡️  DS18B20: 24.5°C
💧 Soil: 801 (Soil is moderately moist)
MQTT: OK
```

## Troubleshooting Guide

### No Sensor Detection
- **Check Power**: Ensure all VCC pins connected to 3.3V
- **Check Ground**: Ensure all GND pins connected to ESP32 GND
- **Check I2C Wiring**: Verify SDA (GPIO 21) and SCL (GPIO 22) connections
- **I2C Scanner**: Run I2C scanner to detect all devices

### ESP-NOW Communication Fails
- **MAC Address**: Verify receiver ESP32 MAC address is correct
- **Distance**: Ensure ESP32 modules are within communication range (typically <50m)
- **Interference**: Check for WiFi or other 2.4GHz interference
- **Power**: Ensure both ESP32 modules have stable power supply

### Inaccurate Readings
- **Calibration**: Recalibrate soil moisture sensor for your specific setup
- **Placement**: Ensure sensors are in appropriate locations for measurement
- **Warm-up Time**: Allow sensors to stabilize after power-on (2-5 minutes)

### LCD Not Working
- **I2C Address**: Verify LCD I2C address is 0x27 (or update code if different)
- **Contrast**: Adjust LCD contrast potentiometer if visible
- **Backlight**: Check if backlight is enabled in code

This wiring guide provides complete instructions for setting up the multi-sensor farm monitoring system with ESP-NOW peer-to-peer communication.