# ESP-NOW Dual Sensor Data Update

## Overview
Updated the ESP-NOW communication system to transmit both AHT21 and DHT22 sensor data separately to ESP32#2, allowing for comprehensive temperature and humidity monitoring from both sensors.

## Data Structure Changes

### Updated `sensor_data_t` Structure
The ESP-NOW data structure has been expanded to include separate fields for both sensors:

```cpp
typedef struct sensor_data_struct {
    unsigned long timestamp;
    
    // AHT21 sensor data
    float aht21_temperature;
    float aht21_humidity;
    bool aht21_valid;
    
    // DHT22 sensor data
    float dht22_temperature;
    float dht22_humidity;
    bool dht22_valid;
    
    // Other sensors (unchanged)
    float soil_moisture;
    float ds18b20_temp;
    uint16_t ens_tvoc;
    uint16_t ens_eco2;
    uint8_t ens_aqi;
    float ldr_light_percentage;
    int ldr_raw_value;
    int ldr_digital_value;
    char status[20];
} sensor_data_t;
```

## Changes Made

### 1. Sender Code (Main ESP32)
**File: `include/espnow_comm.h`**
- ✅ Updated sensor_data_t structure to include separate AHT21 and DHT22 fields
- ✅ Added validity flags for each sensor

**File: `src/main.cpp`**
- ✅ Modified sensor data population to send both sensor readings
- ✅ Sends all sensor data regardless of validity (with validity flags)
- ✅ Maintains backward compatibility with existing validation logic

**File: `src/espnow_comm.cpp`**
- ✅ Updated debug output to show both sensor readings
- ✅ Enhanced transmission logging with separate AHT21/DHT22 status

### 2. Receiver Code (ESP32#2)
**File: `esp32_2/include/sensor_data.h`**
- ✅ Updated sensor_data_t structure to match sender
- ✅ Added separate fields for AHT21 and DHT22 data

**File: `esp32_2/src/main.cpp`**
- ✅ Enhanced data reception callback to display both sensors
- ✅ Shows validity status for each sensor with ✅/❌ indicators
- ✅ Improved data presentation with clear sensor separation

## Data Transmission Flow

### Sender Process:
1. **Read AHT21 sensor** → Store in `dht.aht_temp`, `dht.aht_humidity`
2. **Read DHT22 sensor** → Store in `dht.dht22_temp`, `dht.dht22_humidity`
3. **Validate both sensors** → Set `ahtValid` and `dht22Valid` flags
4. **Populate sensor_data_t**:
   - AHT21 data: `aht21_temperature`, `aht21_humidity`, `aht21_valid`
   - DHT22 data: `dht22_temperature`, `dht22_humidity`, `dht22_valid`
   - Other sensors: soil moisture, DS18B20, ENS160, LDR data
5. **Transmit via ESP-NOW** to ESP32#2

### Receiver Process:
1. **Receive ESP-NOW data** → Copy to `sensor_data_t` structure
2. **Display both sensors**:
   ```
   🌡️  AHT21 Sensor:
     Temperature: 25.3°C ✅
     Humidity: 60.2% ✅
   
   🌡️  DHT22 Sensor:
     Temperature: 25.1°C ✅
     Humidity: 59.8% ✅
   ```
3. **Show other sensors** with detailed information

## Benefits of Dual Sensor Support

### 1. **Redundancy**: If one sensor fails, you still have data from the other
### 2. **Validation**: Compare readings between sensors for accuracy verification
### 3. **Flexibility**: Use either or both sensors depending on your application needs
### 4. **Monitoring**: Track both sensors independently with individual validity flags

## Expected Output

### Sender Serial Output:
```
AHT21: T=25.3°C, H=60.2% OK | DHT22: T=25.1°C, H=59.8% OK
Other: Soil=45%, DS18B20=24.8°C, TVOC=120, eCO2=400, AQI=2, LDR=75.3%
```

### Receiver Serial Output:
```
📊 Sensor Data Received:
🌡️  AHT21 Sensor:
  Temperature: 25.3°C ✅
  Humidity: 60.2% ✅

🌡️  DHT22 Sensor:
  Temperature: 25.1°C ✅
  Humidity: 59.8% ✅

📊 Other Sensors:
  Soil Moisture: 45.0%
  DS18B20 Temp: 24.8°C
  ENS160 TVOC: 120
  ENS160 eCO2: 400
  ENS160 AQI: 2
  LDR Light: 75.3% (Raw: 3072, Digital: 1)
  Status: OK
  Timestamp: 1703587200
```

## Usage Notes

- **Both sensors are read and transmitted** regardless of validity
- **Validity flags indicate sensor health** (true = good reading, false = invalid/unreliable)
- **Sender continues operating** even if one sensor fails
- **Receiver can distinguish** between AHT21 and DHT22 data for logging/processing

This update provides comprehensive dual-sensor temperature and humidity monitoring while maintaining system reliability and data integrity.