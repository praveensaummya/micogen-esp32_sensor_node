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
  DhtData dht = readDhtData();
  float ds_temp = readDs18B20Data();
  int soil = readSoilMoistureData();

  // Display on LCD
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print(F("T:"));
  lcd.print(dht.t22, 1);
  lcd.print(F(" H:"));
  lcd.print(dht.h22, 1);

  lcd.setCursor(0, 1);
  lcd.print(F("S:"));
  lcd.print(soil);
  lcd.print(F("% DS:"));
  lcd.print(ds_temp, 1);

   
  Serial.print(F("T:"));
  Serial.print(dht.t22, 1);
  Serial.print(F(" H:"));
  Serial.print(dht.h22, 1);

  Serial.print(F(" S:"));
  Serial.print(soil);
  Serial.print(F("% DS:"));
  Serial.print(ds_temp, 1);
  Serial.println(); // End line for next readings

  delay(3500);// Wait for the next reading
}
