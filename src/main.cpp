#include <Arduino.h>
#include <DHT.h>
#include <OneWire.h>
#include <DallasTemperature.h>
#include <LiquidCrystal_I2C.h>
#include <Wire.h>

// --- FORWARD DECLARATIONS ---
// DHT sensors
extern DHT dht11;
extern DHT dht22;

// DS18B20 sensor
extern OneWire oneWire;
extern DallasTemperature ds18b20_sensor;

// LCD display
extern LiquidCrystal_I2C lcd;

// Constants
extern const int LCD_SDA_PIN;
extern const int LCD_SCL_PIN;
extern const int SOIL_MOISTURE_PIN;
extern const int DRY_CALIBRATION_VALUE;
extern const int WET_CALIBRATION_VALUE;

// --- DATA STRUCTURES ---
struct DhtData {
  float h11, t11, h22, t22;
};

// --- FUNCTION DECLARATIONS ---
DhtData readDhtData(bool isSetup = false);
float readDs18B20Data(bool isSetup = false);
int readSoilMoistureData();

void setup() {
  Serial.begin(115200);
  Serial.println(F("=== ESP32 MUSHROOM FARM STARTING ==="));
  
  // Initialize Wire/I2C first
  Wire.begin(LCD_SDA_PIN, LCD_SCL_PIN);
  Serial.println(F("I2C initialized"));
  
  // Add small delay for stability
  delay(100);

  // Initialize sensors one by one with error handling and delays
  Serial.println(F("Initializing DHT11..."));
  readDhtData(true);
  delay(200); // Small delay between sensor initializations
  Serial.println(F("DHT sensors initialized"));
  
  Serial.println(F("Initializing DS18B20..."));
  readDs18B20Data(true);
  delay(200);
  Serial.println(F("DS18B20 initialized"));
  
  // Initialize LCD last (this often causes issues)
  Serial.println(F("Initializing LCD..."));
  
  // Try LCD initialization with fallback
  lcd.init();
  delay(200); // Important delay for LCD initialization
  lcd.backlight();
  delay(100);
  lcd.clear();
  delay(100);
  lcd.setCursor(0, 0);
  lcd.print(F("Mashroom Farm"));
  lcd.setCursor(0, 1);
  lcd.print(F("Starting..."));
  Serial.println(F("LCD initialized"));
  
  Serial.println(F("=== ALL SYSTEMS READY ==="));
  delay(500); // Final delay before main loop
}

void loop() {
  // Add delay before sensor reading (DHT sensors need time between reads)
  delay(2000); // 2 second delay between readings
  
  DhtData dht = readDhtData();
  float ds_temp = readDs18B20Data();
  int soil = readSoilMoistureData();

  // Format sensor data with validation
  // More realistic validation ranges
  bool dht11Valid = !isnan(dht.t11) && !isnan(dht.h11) && 
                    dht.t11 >= -10 && dht.t11 <= 60 && 
                    dht.h11 >= 0 && dht.h11 <= 100 &&
                    dht.t11 < 100 && dht.h11 < 500; // Filter out extreme errors
  
  bool dht22Valid = !isnan(dht.t22) && !isnan(dht.h22) && 
                    dht.t22 >= -40 && dht.t22 <= 100 && 
                    dht.h22 >= 0 && dht.h22 <= 100 &&
                    dht.t22 < 200 && dht.h22 < 500; // Filter out extreme errors

  // Display on LCD - show main sensor (DHT22 if valid, otherwise DHT11)
  lcd.clear();
  lcd.setCursor(0, 0);
  
  if (dht22Valid) {
    lcd.print(F("T:"));
    lcd.print(dht.t22, 1);
    lcd.print(F("C H:"));
    lcd.print(dht.h22, 0);
    lcd.print(F("%"));
  } else if (dht11Valid) {
    lcd.print(F("T:"));
    lcd.print(dht.t11, 1);
    lcd.print(F("C H:"));
    lcd.print(dht.h11, 0);
    lcd.print(F("%"));
  } else {
    lcd.print(F("T:ERR H:ERR%"));
  }

  lcd.setCursor(0, 1);
  lcd.print(F("S:"));
  lcd.print(soil);
  lcd.print(F("% DS:"));
  lcd.print(ds_temp, 1);
  lcd.print(F("C"));

  // Detailed Serial output with both sensors
  Serial.println(F("=== MUSHROOM FARM SENSORS ==="));
  
  // DHT11 readings
  Serial.print(F("DHT11 - "));
  if (dht11Valid) {
    Serial.print(F("Temp: "));
    Serial.print(dht.t11, 1);
    Serial.print(F("°C, Humidity: "));
    Serial.print(dht.h11, 0);
    Serial.print(F("%"));
  } else {
    if (isnan(dht.t11) || isnan(dht.h11)) {
      Serial.print(F("NO DATA - Check sensor connection"));
    } else if (dht.t11 >= 100 || dht.h11 >= 500) {
      Serial.print(F("INVALID - Sensor error/wiring issue"));
    } else {
      Serial.print(F("OUT OF RANGE - Possible sensor malfunction"));
    }
  }
  Serial.println();

  // DHT22 readings  
  Serial.print(F("DHT22 - "));
  if (dht22Valid) {
    Serial.print(F("Temp: "));
    Serial.print(dht.t22, 1);
    Serial.print(F("°C, Humidity: "));
    Serial.print(dht.h22, 0);
    Serial.print(F("%"));
  } else {
    if (isnan(dht.t22) || isnan(dht.h22)) {
      Serial.print(F("NO DATA - Check sensor connection"));
    } else if (dht.t22 >= 200 || dht.h22 >= 500) {
      Serial.print(F("INVALID - Sensor error/wiring issue"));
    } else {
      Serial.print(F("OUT OF RANGE - Possible sensor malfunction"));
    }
  }
  Serial.println();

  // DS18B20 and Soil
  Serial.print(F("DS18B20: "));
  if (ds_temp != -999.0) {
    Serial.print(ds_temp, 1);
    Serial.print(F("°C"));
  } else {
    Serial.print(F("ERROR"));
  }
  
  Serial.print(F(", Soil: "));
  Serial.print(soil);
  Serial.print(F("%"));
  
  Serial.println(F("\n---"));

  delay(3500);// Wait for the next reading
}
