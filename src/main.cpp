#include <Arduino.h>
#include <DHT.h>
#include <OneWire.h>
#include <DallasTemperature.h>
#include <LiquidCrystal_I2C.h>
#include <Wire.h>
#include <time.h>
#include <AHTxx.h>
#include <ScioSense_ENS16x.h>
#include <esp_now.h>

// --- Project Modules ---
#include "config.h"
#include "data_payload.h"
#include "espnow_comm.h"
#include "debug.h"

#define ENS160_I2C_ADDRESS 0x52 // ENS160 default I2C address

// --- FORWARD DECLARATIONS ---
// Sensors
extern AHTxx aht20;
extern DHT dht22;

// DS18B20 sensor
extern OneWire oneWire;
extern DallasTemperature ds18b20_sensor;

// LCD display
extern LiquidCrystal_I2C lcd;

// ENS160 sensor instances for multiple I2C address support
extern ENS160 ens160_addr0;
extern ENS160 ens160_addr1;
extern ENS160* activeEns160;
extern bool ens160Available;

// Constants available from config.h

// --- FUNCTION DECLARATIONS ---
DhtData readDhtData(bool isSetup = false);
float readDs18B20Data(bool isSetup = false);
float readLDRData(bool isSetup = false);
int getLDRRawValue();
int getLDRDigitalValue();
void getAllLDRData(float* lightPercentage, int* rawValue, int* digitalValue);
int readSoilMoistureData();
bool initializeENS160();

// Data structures - using DhtData from data_payload.h

// --- ENS160 sensor instances for multiple I2C address support ---
ENS160 ens160_addr0; // I²C address 0x52
ENS160 ens160_addr1; // I²C address 0x53
ENS160* activeEns160 = nullptr;
bool ens160Available = false;

// --- Globals for Orchestration ---
ESPNOWComm espNowComm; // ESP-NOW communication manager
unsigned long lastSendTime = 0;
const unsigned long SEND_INTERVAL = 20000; // 60-second send interval

// AHT21 heating detection and monitoring (keeping this useful feature)
float lastAhtTemp = 0.0;
unsigned long lastAhtTempTime = 0;
const float TEMP_RISE_THRESHOLD = 2.0; // Alert if temp rises more than 2°C quickly
const unsigned long TEMP_RISE_TIME = 300000; // 5 minutes for detection window



// --- Helper: Get Time ---
unsigned long getCurrentTime() {
    time_t now;
    struct tm timeinfo;
    // Set NTP: UTC+5:30
    if (!getLocalTime(&timeinfo)) return millis() / 1000;
    time(&now);
    return now;
}

bool initializeENS160() {
    Serial.println("Initializing ENS160...");
    
    // Try address 0x52
    Serial.println("   Trying ENS160 address 0x52...");
    ens160_addr0.begin(&Wire, 0x52);
    if (ens160_addr0.init()) {
        Serial.println("   ✅ ENS160 found at address 0x52");
        
        if (ens160_addr0.startStandardMeasure() == RESULT_OK) {
            Serial.println("   ✅ ENS160 started standard measurement mode");
            activeEns160 = &ens160_addr0;
            ens160Available = true;
            return true;
        }
    }
    
    // Try address 0x53
    Serial.println("   Trying ENS160 address 0x53...");
    ens160_addr1.begin(&Wire, 0x53);
    if (ens160_addr1.init()) {
        Serial.println("   ✅ ENS160 found at address 0x53");
        
        if (ens160_addr1.startStandardMeasure() == RESULT_OK) {
            Serial.println("   ✅ ENS160 started standard measurement mode");
            activeEns160 = &ens160_addr1;
            ens160Available = true;
            return true;
        }
    }
    
    Serial.println("   ❌ ENS160 not found at either address");
    return false;
}



// --- Serial Command Processing ---
void processSerialCommands() {
    if (Serial.available()) {
        String command = Serial.readString();
        command.trim();
        command.toLowerCase();
        
        if (command == "status") {
            Serial.println("ESP-NOW Communication Status:");
            Serial.printf("ESP-NOW Initialized: %s\n", espNowComm.isInitialized() ? "Yes" : "No");
            Serial.printf("Local MAC Address: %s\n", WiFi.macAddress().c_str());
        } else if (command == "aht21") {
            Serial.println("🌡️  AHT21 Status:");
            Serial.printf("  Last temperature: %.1f°C\n", lastAhtTemp);
            Serial.printf("  Heating threshold: %.1f°C rise in 5 minutes\n", TEMP_RISE_THRESHOLD);
        } else if (command == "cool") {
            Serial.println("🧊 AHT21 Cooling Mode:");
            delay(5000); // 5 second cooling period
            
            // Re-initialize if needed
            if (!aht20.begin()) {
                Serial.println("⚠️  AHT21: Re-initialization needed after power cycle");
            }
        } else if (command == "help") {
            Debug::serialHelp();
            Serial.println("ESP-NOW Commands:");
            Serial.println("  status  - Show ESP-NOW communication status");
            Serial.println("  aht21   - Show AHT21 status and heating info");
            Serial.println("  cool    - Power cycle AHT21 to prevent heating");
        } else {
            Debug::unknownCommand(command);
        }
    }
}

// --- AHT21 Heating Detection Function (keeping this useful feature) ---
void updateAHT21Status(float temperature) {
    unsigned long currentTime = millis();
    
    // Store current reading for heating detection
    if (lastAhtTemp > 0) {
        float tempDiff = abs(temperature - lastAhtTemp);
        unsigned long timeDiff = currentTime - lastAhtTempTime;
        
        // Alert if temperature rise is suspicious (heating)
        if (tempDiff > TEMP_RISE_THRESHOLD && timeDiff < TEMP_RISE_TIME) {
            Serial.printf("⚠️  AHT21 HEATING DETECTED! Temp rise: %.1f°C in %.0f seconds\n", 
                         tempDiff, timeDiff / 1000.0);
            Serial.println("💡 Suggestion: Consider increasing reading interval");
        }
    }
    
    lastAhtTemp = temperature;
    lastAhtTempTime = currentTime;
}



void setup() {
  Serial.begin(115200);
  Debug::systemStart();
  
  // Initialize Wire/I2C first (using ESP32 default I2C pins: SDA=21, SCL=22)
  Wire.begin(LCD_SDA_PIN, LCD_SCL_PIN);
  
  // Initialize AHT20 sensor with proper error checking (following AHT20_Serial.ino example)
  Debug::aht20InitStart();
  while (aht20.begin() != true)
  {
    Debug::aht20InitFailed();
    delay(5000);
  }
  Debug::aht20InitSuccess();
  
  // Initialize ENS160 sensor with improved multi-address support
  if (initializeENS160()) {
    Debug::ens160InitSuccess();
  } else {
    Debug::ens160InitFailed(5);
  }
  
  // Initialize other sensors
  readDs18B20Data(true);
  readDhtData(true);
  readLDRData(true); // Initialize LDR sensor
  
  // Initialize LCD
  lcd.init();
  lcd.backlight();
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print(F("Mashroom Farm"));
  lcd.setCursor(0, 1);
  lcd.print(F("Initializing..."));
  delay(1000);

  // Initialize ESP-NOW communication
  espNowComm.initialize();

  // Display ready message
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print(F("System Ready"));
  
  Debug::systemReady();
  
  Debug::serialHelp();
}

void loop() {
    // Process any serial commands
    processSerialCommands();
  
    // Check if it's time to send data
    if (millis() - lastSendTime > SEND_INTERVAL || lastSendTime == 0) {
        lastSendTime = millis();

        // Simple sensor reading - read all sensors every 60 seconds
        Serial.println(" Reading all sensors...");
        delay(2000); // 2 second delay before sensor reading
        
        DhtData dht = readDhtData();
        float ds_temp = readDs18B20Data();
        int soil = readSoilMoistureData();
        float ldr_light = readLDRData(); // Read LDR sensor data
        unsigned long currentTimestamp = getCurrentTime();
        
        // Update AHT21 status for heating detection (keeping this useful feature)
        if (!isnan(dht.aht_temp)) {
            updateAHT21Status(dht.aht_temp);
        }
        
        // Read ENS160 data using improved pointer-based approach
        uint16_t ens_tvoc = 0, ens_eco2 = 0;
        uint8_t ens_aqi = 0;
        
        // Only try to read ENS160 data if sensor was successfully initialized
        if (ens160Available && activeEns160 != nullptr) {
            if (activeEns160->update() == RESULT_OK && activeEns160->hasNewData()) {
                ens_aqi = (uint8_t)activeEns160->getAirQualityIndex_UBA();
                ens_tvoc = activeEns160->getTvoc();
                ens_eco2 = activeEns160->getEco2();
                dht.ens_aqi = ens_aqi;
                dht.ens_tvoc = ens_tvoc;
                dht.ens_eco2 = ens_eco2;
            }
        } else {
            // Sensor not connected, set default values
            dht.ens_aqi = 0;
            dht.ens_tvoc = 0;
            dht.ens_eco2 = 0;
        }
        
        // Set LDR data (get actual values from LDR sensor)
        dht.ldr_light_percentage = ldr_light;
        dht.ldr_raw_value = getLDRRawValue();
        dht.ldr_digital_value = getLDRDigitalValue();
        
        // Format sensor data with validation
        bool ahtValid = !isnan(dht.aht_temp) && !isnan(dht.aht_humidity) && 
                        dht.aht_temp >= -40 && dht.aht_temp <= 85 && 
                        dht.aht_humidity >= 0 && dht.aht_humidity <= 100 &&
                        dht.aht_temp < 200 && dht.aht_humidity < 500; // Filter out extreme errors
        
        bool dht22Valid = !isnan(dht.dht22_temp) && !isnan(dht.dht22_humidity) && 
                          dht.dht22_temp >= -40 && dht.dht22_temp <= 100 && 
                          dht.dht22_humidity >= 0 && dht.dht22_humidity <= 100 &&
                          dht.dht22_temp < 200 && dht.dht22_humidity < 500; // Filter out extreme errors

        bool ensValid = (ens_tvoc > 0 && ens_tvoc < 60000) && 
                        (ens_eco2 > 0 && ens_eco2 < 60000);

        // Display on LCD - show main sensor (AHT21 if valid, otherwise DHT22)
        lcd.clear();
        lcd.setCursor(0, 0);
        
        if (ahtValid) {
          lcd.print(F("T:"));
          lcd.print(dht.aht_temp, 1);
          lcd.print(F("°C H:"));
          lcd.print(dht.aht_humidity, 0);
          lcd.print(F("%"));
        } else if (dht22Valid) {
          lcd.print(F("T:"));
          lcd.print(dht.dht22_temp, 1);
          lcd.print(F("°C H:"));
          lcd.print(dht.dht22_humidity, 0);
          lcd.print(F("%"));
        } else {
          lcd.print(F("T:ERR H:ERR%"));
        }

        // Update bottom line with ESP-NOW status and soil data
        lcd.setCursor(0, 1);
        if (espNowComm.isInitialized()) {
          lcd.print(F("ESPNOW:OK S:"));
        } else {
          lcd.print(F("ESPNOW:NO S:"));
        }
        lcd.print(soil);
        lcd.print(F("% L:"));
        lcd.print((int)dht.ldr_light_percentage);
        lcd.print(F("%"));

        // Serial output
        Debug::aht21Data(dht.aht_temp, dht.aht_humidity, ahtValid);
        Debug::dht22Data(dht.dht22_temp, dht.dht22_humidity, dht22Valid);
        Debug::ens160Data(dht.ens_tvoc, dht.ens_eco2, dht.ens_aqi, ensValid);
        Debug::ldrData(dht.ldr_light_percentage, dht.ldr_raw_value, dht.ldr_digital_value, true);
        
        Serial.print(F("\nDS: "));
        Serial.print(ds_temp, 1);
        Serial.print(F("°C Soil:"));
        Serial.print(soil);
        Serial.print(F("% ESPNOW:"));
        Serial.println(espNowComm.isInitialized() ? F("OK") : F("NO"));
        
        // Create sensor_data_t directly (no JSON overhead)
        sensor_data_t sensorData;
        memset(&sensorData, 0, sizeof(sensorData));
        sensorData.timestamp = currentTimestamp;
        
        // Use AHT21 data if valid, otherwise use DHT22 data
        if (ahtValid) {
            sensorData.temperature = dht.aht_temp;
            sensorData.humidity = dht.aht_humidity;
        } else if (dht22Valid) {
            sensorData.temperature = dht.dht22_temp;
            sensorData.humidity = dht.dht22_humidity;
        } else {
            sensorData.temperature = -999.0f; // Invalid value
            sensorData.humidity = -999.0f;
        }
        
        sensorData.soil_moisture = (float)soil;
        sensorData.ds18b20_temp = ds_temp;
        sensorData.ens_tvoc = ens_tvoc;
        sensorData.ens_eco2 = ens_eco2;
        sensorData.ens_aqi = ens_aqi;
        sensorData.ldr_light_percentage = dht.ldr_light_percentage;
        sensorData.ldr_raw_value = dht.ldr_raw_value;
        sensorData.ldr_digital_value = dht.ldr_digital_value;
        strcpy(sensorData.status, "OK");


        
        // Send data to ESP32#2 via ESP-NOW
        bool dataSent = false;
        // ESP-NOW works independently of WiFi, no connection required
        unsigned long sendStartTime = millis();
        const unsigned long ESPNOW_TIMEOUT = 10000; // 10 second timeout
        
        // Print start message only once
        Serial.print("Attempting ESP-NOW transmission");
        
        // Run ESP-NOW operation with timeout
        bool timeoutOccurred = false;
        while ((millis() - sendStartTime < ESPNOW_TIMEOUT) && !timeoutOccurred) {
            dataSent = espNowComm.sendSensorData(sensorData);
            unsigned long elapsed = millis() - sendStartTime;
            
            // Add dots for each attempt to show progress
            Serial.print(".");
            
            if (elapsed > ESPNOW_TIMEOUT) {
                timeoutOccurred = true;
                Serial.println(" - timeout");
                break;
            }
            
            if (dataSent || timeoutOccurred) {
                Serial.println(" - done");
                break;
            }
            
            // Small delay to prevent tight loop
            delay(100);
        }
        
        unsigned long sendDuration = millis() - sendStartTime;
        Serial.printf("\n ESP-NOW send duration: %lu ms\n", sendDuration);
        
        if (dataSent) {
            Serial.println(" ESP-NOW transmission successful");
        } else if (timeoutOccurred) {
            Serial.println(" ESP-NOW transmission timed out");
        } else {
            Serial.println(" ESP-NOW transmission failed");
        }

        Debug::separator();
    }

    delay(3500); // Wait for the next reading
}