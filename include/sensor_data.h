#ifndef SENSOR_DATA_H
#define SENSOR_DATA_H

#include <Arduino.h>

// Structure to match incoming sensor data (including LDR)
typedef struct {
    unsigned long timestamp;
    // AHT21 sensor data
    float aht21_temperature;
    float aht21_humidity;
    bool aht21_valid;
    // DHT22 sensor data
    float dht22_temperature;
    float dht22_humidity;
    bool dht22_valid;
    // Other sensors
    float soil_moisture;
    float ds18b20_temp;
    uint16_t ens_tvoc;
    uint16_t ens_eco2;
    uint8_t ens_aqi;
    // LDR v2: raw ADC value (0-4095 on the ESP32 12-bit ADC; 0 = bright,
    // 4095 = dark) plus the derived light percentage (0-100%). The digital
    // 0/1 field was removed.
    float ldr_light_percentage;    // LDR light intensity percentage (0-100%)
    float ldr_raw_value;           // LDR raw ADC value (0-4095)
    char status[20];
} sensor_data_t;

// Raw AHT21 + DHT22 reading returned by readDhtData() (src/sensors/dht_data.cpp).
// Single shared definition - previously duplicated in data_payload.h and
// dht_data.cpp with DIFFERENT sizes (an ODR violation); LDR fields are filled
// in by main.cpp right after the call.
struct DhtData {
    float aht_temp, aht_humidity;      // AHT21 temperature and humidity
    float dht22_temp, dht22_humidity;  // DHT22 temperature and humidity (comparison)
    uint16_t ens_tvoc;                 // Total Volatile Organic Compounds
    uint16_t ens_eco2;                 // Equivalent CO2
    uint8_t ens_aqi;                   // Air Quality Index
    float ldr_light_percentage;        // LDR light intensity percentage (0-100%)
    float ldr_raw_value;               // LDR raw ADC value (0-4095)
} __attribute__((packed));

#endif