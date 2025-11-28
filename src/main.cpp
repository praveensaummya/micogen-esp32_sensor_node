#include <Arduino.h>
#include <DHT.h>
#include <OneWire.h>
#include <DallasTemperature.h>
#include <LiquidCrystal_I2C.h>
#include <Wire.h>
#include <WiFi.h>
#include <time.h>

// --- Project Modules ---
#include "config.h"
#include "firebase_api.h"
#include "data_payload.h"

// --- FORWARD DECLARATIONS ---
// DHT sensors
extern DHT dht11;
extern DHT dht22;

// DS18B20 sensor
extern OneWire oneWire;
extern DallasTemperature ds18b20_sensor;

// LCD display
extern LiquidCrystal_I2C lcd;

// Constants available from config.h

// --- FUNCTION DECLARATIONS ---
DhtData readDhtData(bool isSetup = false);
float readDs18B20Data(bool isSetup = false);
int readSoilMoistureData();

// --- Globals for Orchestration ---
FirebaseManager fbManager; // Instantiates the Firebase client
unsigned long lastSendTime = 0;
const unsigned long SEND_INTERVAL = 60000; // Adjusted for a more reasonable 60-second send interval

// --- Helper: Get Time ---
unsigned long getCurrentTime() {
    time_t now;
    struct tm timeinfo;
    // Set NTP: UTC+5:30
    if (!getLocalTime(&timeinfo)) return millis() / 1000;
    time(&now);
    return now;
}

void setupWiFi() {
    // Setting NTP to Sri Lanka Standard Time (SLST): UTC+5:30 (19800 seconds offset)
    configTime(19800, 0, "pool.ntp.org"); 

    WiFi.mode(WIFI_STA);
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
    Serial.print("Connecting to WiFi");
    int i = 0;
    while (WiFi.status() != WL_CONNECTED) {
        Serial.print('.');
        delay(1000);
        if (i++ > 20) {
            Serial.println("Failed to connect. System Halted.");
            // You may want to add a restart here
            while(true); 
        }
    }
    Serial.println("\nConnected to WiFi!");
}

void setup() {
  Serial.begin(115200);
  Serial.println(F("Mushroom Farm Starting"));
  
  // Initialize Wire/I2C first
  Wire.begin(LCD_SDA_PIN, LCD_SCL_PIN);
  
  // Initialize sensors with minimal output
  readDhtData(true);
  readDs18B20Data(true);
  
  // Initialize LCD
  lcd.init();
  lcd.backlight();
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print(F("Mashroom Farm"));
  lcd.setCursor(0, 1);
  lcd.print(F("Initializing..."));
  delay(1000);

  // Connect to WiFi
  setupWiFi();

  fbManager.ensureAuthenticated();

  // Display ready message
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print(F("System Ready"));
  
  Serial.println(F("System Ready"));
}

void loop() {

    // Check interval
    if (WiFi.status() == WL_CONNECTED && (millis() - lastSendTime > SEND_INTERVAL || lastSendTime == 0)) {
        lastSendTime = millis();

  // Add delay before sensor reading (DHT sensors need time between reads)
  delay(2000); // 2 second delay between readings
  
  DhtData dht = readDhtData();
  float ds_temp = readDs18B20Data();
  int soil = readSoilMoistureData();
  unsigned long currentTimestamp = getCurrentTime();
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

  // Minimal Serial output for production
  if (dht11Valid) {
    Serial.print(F("DHT11: "));
    Serial.print(dht.t11, 1);
    Serial.print(F("C H: "));
    Serial.print(dht.h11, 0);
    Serial.println(F("%"));
  }else{
    Serial.println(F("DHT11: ERR"));
  }
  
  if (dht22Valid) {
    Serial.print(F("DHT22: "));
    Serial.print(dht.t22, 1);
    Serial.print(F("C H: "));
    Serial.print(dht.h22, 0);
    Serial.println(F("%"));
  }else{
    Serial.println(F("DHT22: ERR"));
  }
  
  Serial.print(F("DS:   "));
  Serial.print(ds_temp, 1);
  Serial.print(F("C Soil:"));
  Serial.print(soil);
  Serial.println(F("%"));

  // Create JSON payload(translator)
  String payload = createDataPayload(dht, ds_temp, soil, currentTimestamp);

  // Send data to Firebase
  if (fbManager.sendData(payload, currentTimestamp)) {
    Serial.println(F("Data sent to Firebase successfully!"));
  } else {
    Serial.println(F("Failed to send data to Firebase."));
  }

  Serial.println(F("------------------"));

  } else if (WiFi.status() != WL_CONNECTED) {
        Serial.println(F("WiFi disconnected. Reconnecting..."));
        setupWiFi();
  }


  delay(3500);// Wait for the next reading
}
