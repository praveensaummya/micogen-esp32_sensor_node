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
  Wire.begin(LCD_SDA_PIN, LCD_SCL_PIN);
  Serial.println("--- System Initializing ---");

  readDhtData(true);
  readDs18B20Data(true);

  // Initialize LCD
  lcd.init();
  lcd.backlight();
  lcd.setCursor(0, 0);
  lcd.print("Mashroom Farm");
  lcd.setCursor(0, 1);
  lcd.print("Initializing...");

  Serial.println("--- Sensors Ready ---");
}

void loop() {
  DhtData dht = readDhtData();
  float ds_temp = readDs18B20Data();
  int soil = readSoilMoistureData();

  // Display on LCD
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("T:");
  lcd.print(dht.t22, 1);
  lcd.print(" H:");
  lcd.print(dht.h22, 1);

  lcd.setCursor(0, 1);
  lcd.print("S:");
  lcd.print(soil);
  lcd.print("% DS:");
  lcd.print(ds_temp, 1);

  Serial.println("---------------------------------");
  delay(3500);// Wait for the next reading
}
