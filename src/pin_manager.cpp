#include <Arduino.h>
#include <DHT.h>
#include <OneWire.h>
#include <DallasTemperature.h>
#include <LiquidCrystal_I2C.h>
#include <Wire.h>

// --- PIN DEFINITIONS ---
// Use extern const to ensure definitions are accessible to linker
extern const int DHT11_GPIO_PIN = 4;
extern const int DHT22_GPIO_PIN = 2;

extern const int ONE_WIRE_BUS = 5; //DS18B20 sensor

extern const int SOIL_MOISTURE_PIN = 36;

// Check your module for the correct I2C address (0x27 or 0x3F are common)
extern const uint8_t LCD_ADDRESS = 0x27;
extern const uint8_t LCD_COLS = 16;
extern const uint8_t LCD_ROW = 2;

// I2C pins for LCD (ESP32 default)
extern const int LCD_SDA_PIN = 21;
extern const int LCD_SCL_PIN = 22;

// --- SENSOR TYPE DEFINITIONS ---

#define DHTTYPE_11 DHT11
#define DHTTYPE_22 DHT22 


// --- SENSOR OBJECTS ---

// These global objects are used by 'dht11_dht22_data.ino,'
DHT dht11(DHT11_GPIO_PIN, DHTTYPE_11);
DHT dht22(DHT22_GPIO_PIN, DHTTYPE_22);

//DS18B20 object 
OneWire oneWire(ONE_WIRE_BUS);

// Passing the oneWire reference to Dallas Temperature sensor
DallasTemperature ds18b20_sensor(&oneWire);

//Soil moisture

extern const int DRY_CALIBRATION_VALUE = 3070; //Value is High when so Dry  
extern const int WET_CALIBRATION_VALUE = 2031; //Value is Low when so wet


LiquidCrystal_I2C lcd(LCD_ADDRESS,LCD_COLS,LCD_ROW);









