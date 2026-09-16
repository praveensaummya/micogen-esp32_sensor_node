#ifndef CONFIG_H
#define CONFIG_H

#include <Arduino.h>

// --- PIN DEFINITIONS ---
const int DHT22_GPIO_PIN = 4;
const int ONE_WIRE_BUS = 32; 
const int SOIL_MOISTURE_PIN = 33;  // ADC1_CH5 - no WiFi conflict (ADC2 pins do conflict)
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
// NOTE: ADC2 pins (GPIO0,2,4,12-15,25-27) conflict with WiFi - use ADC1 only.
// ADC1 pins: GPIO32,33,34,35,36,37,38,39 (soil moisture uses GPIO33).
const int DO_PIN = 26;  // Digital comparator output (threshold)
const int AO_PIN = 34;  // Analog light level - ADC1_CH6, no WiFi conflict

// --- SENSOR TYPE DEFINITIONS ---
#define DHTTYPE_22 DHT22 

#endif