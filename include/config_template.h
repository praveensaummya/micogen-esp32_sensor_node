#ifndef CONFIG_TEMPLATE_H
#define CONFIG_TEMPLATE_H

#include <Arduino.h>

// === TEMPLATE CONFIGURATION FILE ===
// Copy this file to config.h and fill in your actual values
// NOTE: credentials live in include/secrets.h (copy from secrets_template.h)

// --- WIFI CHANNEL SCANNER CONFIGURATION ---
#define ENABLE_WIFI_CHANNEL_SCANNER true // Enable automatic WiFi channel scanning
#define CHANNEL_SCAN_TIMEOUT_MS 15000 // Timeout for channel scanning (15 seconds)
#define AUTO_CHANNEL_SWITCH true // Automatically switch to better channels on failure
#define MIN_CHANNEL_INTERVAL_MS 30000 // Minimum 30 seconds between channel scans

// Preferred channel settings (set to 0 for auto-select)
#define PREFERRED_CHANNEL 0 // 0 = auto-select, 1-13 = specific channel

// --- PIN DEFINITIONS ---
// These are generally safe to share
// Keep DHT22 for comparison purposes (can be removed later if not needed)
const int DHT22_GPIO_PIN = 2;
const int ONE_WIRE_BUS = 5; 
const int SOIL_MOISTURE_PIN = 36;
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

// --- CALIBRATION VALUES ---
// These depend on your specific sensor calibration
const int DRY_CALIBRATION_VALUE = 3070; // High raw value (low moisture)
const int WET_CALIBRATION_VALUE = 2031; // Low raw value (high moisture)

// --- SENSOR TYPE DEFINITIONS ---
#define DHTTYPE_22 DHT22 

#endif