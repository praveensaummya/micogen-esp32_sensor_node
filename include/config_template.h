#ifndef CONFIG_TEMPLATE_H
#define CONFIG_TEMPLATE_H

#include <Arduino.h>

// === TEMPLATE CONFIGURATION FILE ===
// Copy this file to config.h and fill in your actual credentials
// DO NOT commit config.h to version control!

// --- WIFI AND FIREBASE CREDENTIALS ---
// Replace with your actual credentials
#define WIFI_SSID "Your_WiFi_SSID" 
#define WIFI_PASSWORD "Your_WiFi_Password"
#define WEB_API_KEY "Your_Firebase_Web_API_Key"
#define DATABASE_URL_HOST "your-project.firebaseio.com"
#define USER_EMAIL "your-email@example.com"
#define USER_PASS "Your_Firebase_Password"
#define FIREBASE_TIMEOUT_MS 5000 // Timeout for Firebase REST calls

// --- PIN DEFINITIONS ---
// These are generally safe to share
const int DHT11_GPIO_PIN = 4;
const int DHT22_GPIO_PIN = 2;
const int ONE_WIRE_BUS = 5; 
const int SOIL_MOISTURE_PIN = 36;
const int LCD_SDA_PIN = 21;
const int LCD_SCL_PIN = 22;

// --- LCD DEFINITIONS ---
const uint8_t LCD_ADDRESS = 0x27;
const uint8_t LCD_COLS = 16;
const uint8_t LCD_ROW = 2;

// --- CALIBRATION VALUES ---
// These depend on your specific sensor calibration
const int DRY_CALIBRATION_VALUE = 3070; // High raw value (low moisture)
const int WET_CALIBRATION_VALUE = 2031; // Low raw value (high moisture)

// --- SENSOR TYPE DEFINITIONS ---
#define DHTTYPE_11 DHT11
#define DHTTYPE_22 DHT22 

#endif