#ifndef CONFIG_H
#define CONFIG_H

#include <Arduino.h>

// --- WIFI CHANNEL SCANNER CONFIGURATION ---
#define ENABLE_WIFI_CHANNEL_SCANNER true // Enable automatic WiFi channel scanning
#define CHANNEL_SCAN_TIMEOUT_MS 15000 // Timeout for channel scanning (15 seconds)
#define AUTO_CHANNEL_SWITCH true // Automatically switch to better channels on failure
#define MIN_CHANNEL_INTERVAL_MS 30000 // Minimum 30 seconds between channel scans

// Preferred channel settings (set to 0 for auto-select)
#define PREFERRED_CHANNEL 0 // 0 = auto-select, 1-13 = specific channel

// --- PIN DEFINITIONS ---
const int DHT22_GPIO_PIN = 4;
const int ONE_WIRE_BUS = 32; 
const int SOIL_MOISTURE_PIN = 33;  // Uses ADC2 (no WiFi conflict)
const int LCD_SDA_PIN = 21;
const int LCD_SCL_PIN = 22;

// --- AHT21 (I2C) PINS ---
// AHT21 uses I2C communication (SDA=21, SCL=22 by default)
const int AHT_SDA_PIN = 21;
const int AHT_SCL_PIN = 22;

// --- ENS160 (I2C) PINS ---
// ENS160 uses I2C communication, supports multiple addresses
const int ENS_SDA_PIN = 21;
const int ENS_SCL_PIN = 22;
const uint8_t ENS160_ADDR_PRIMARY = 0x52;   // Primary I2C address
const uint8_t ENS160_ADDR_SECONDARY = 0x53; // Secondary I2C address

// --- LCD DEFINITIONS ---
const uint8_t LCD_ADDRESS = 0x27;
const uint8_t LCD_COLS = 16;
const uint8_t LCD_ROW = 2;

// --- LDR sensor DEFINITIONS ---
// NOTE: GPIO27 is ADC2 which conflicts with WiFi!
// ADC1 pins available: GPIO32,33,34,35,37,38,39
// GPIO36 is used by soil moisture sensor (ADC2)
// GPIO32 is free and perfect for LDR
const int DO_PIN = 26;
const int AO_PIN = 34; // ADC1 pin - no WiFi conflict 

// --- SENSOR TYPE DEFINITIONS ---
#define DHTTYPE_22 DHT22 

#endif