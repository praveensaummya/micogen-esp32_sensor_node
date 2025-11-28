#include <Arduino.h>
#include <DHT.h>
#include <OneWire.h>
#include <DallasTemperature.h>
#include <LiquidCrystal_I2C.h>
#include <Wire.h>
#include <WiFi.h>
#include <time.h>
#include <esp_int_wdt.h>
#include <esp_task_wdt.h>

// --- Project Modules ---
#include "config.h"
#include "firebase_api.h"
#include "data_payload.h"

// Define a unique ID for the loop task (PlatformIO/Arduino uses Task 0 for loop)
#define WDT_TIMEOUT_SEC 10 //watchdog time out set to 10s (fail system reboot)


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
unsigned long lastWifiCheck = 0;
const unsigned long WIFI_CHECK_INTERVAL = 10000; // Check WiFi every 10 seconds
bool wifiConnected = false;

// --- Helper: Get Time ---
unsigned long getCurrentTime() {
    time_t now;
    struct tm timeinfo;
    // Set NTP: UTC+5:30
    if (!getLocalTime(&timeinfo)) return millis() / 1000;
    time(&now);
    return now;
}

bool checkAndReconnectWiFi() {
    static unsigned long lastReconnectAttempt = 0;
    static int reconnectAttempts = 0;
    const unsigned long RECONNECT_DELAY = 5000; // 5 seconds between attempts
    const int MAX_RECONNECT_ATTEMPTS = 3;
    
    bool currentWiFiStatus = (WiFi.status() == WL_CONNECTED);
    
    // If WiFi status changed, update our tracking
    if (currentWiFiStatus != wifiConnected) {
        wifiConnected = currentWiFiStatus;
        if (wifiConnected) {
            Serial.println(F("WiFi connected!"));
            reconnectAttempts = 0; // Reset counter on successful connection
            lcd.setCursor(0, 1);
            lcd.print(F("WiFi Connected    "));
        } else {
            Serial.println(F("WiFi disconnected!"));
            lcd.setCursor(0, 1);
            lcd.print(F("WiFi Disconnected "));
        }
    }
    
    // If WiFi is disconnected and we haven't tried recently, attempt reconnection
    if (!wifiConnected && (millis() - lastReconnectAttempt > RECONNECT_DELAY)) {
        if (reconnectAttempts < MAX_RECONNECT_ATTEMPTS) {
            Serial.printf("WiFi reconnection attempt %d/%d...\n", reconnectAttempts + 1, MAX_RECONNECT_ATTEMPTS);
            lastReconnectAttempt = millis();
            reconnectAttempts++;
            
            WiFi.disconnect();
            WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
            
            // Wait a bit for connection attempt
            delay(2000);
            
            // Check if connection was successful
            if (WiFi.status() == WL_CONNECTED) {
                wifiConnected = true;
                reconnectAttempts = 0;
                Serial.println(F("WiFi reconnection successful!"));
                return true;
            }
        } else {
            Serial.println(F("Max WiFi reconnection attempts reached. Will try again later."));
            reconnectAttempts = 0; // Reset to try again after delay
        }
    }
    
    return wifiConnected;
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
        if (i++ > 30) { // Increased timeout to 30 seconds
            Serial.println("Failed to connect during setup. Will retry in main loop.");
            break;
        }
    }
    
    if (WiFi.status() == WL_CONNECTED) {
        wifiConnected = true;
        Serial.println("\nConnected to WiFi!");
        Serial.printf("IP address: %s\n", WiFi.localIP().toString().c_str());
    } else {
        wifiConnected = false;
        Serial.println("\nInitial WiFi connection failed. Will retry automatically.");
    }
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
  // Set up the Task Watchdog Timer (TWDT)
    esp_task_wdt_init(WDT_TIMEOUT_SEC, true); // true = enable automatic reboot on timeout
    esp_task_wdt_add(NULL); // Add the current running task (main loop) to the watchdog list

    Serial.printf("WDT Enabled with %d second timeout.\n", WDT_TIMEOUT_SEC);
}

void loop() {
    // Check and reconnect WiFi if needed (every 10 seconds)
    if (millis() - lastWifiCheck > WIFI_CHECK_INTERVAL) {
        checkAndReconnectWiFi();
        lastWifiCheck = millis();
    }
 
    // Check if it's time to send data
    if (wifiConnected && (millis() - lastSendTime > SEND_INTERVAL || lastSendTime == 0)) {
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

        // Update bottom line with WiFi status and soil data
        lcd.setCursor(0, 1);
        if (wifiConnected) {
          lcd.print(F("WiFi:OK S:"));
        } else {
          lcd.print(F("WiFi:NO S:"));
        }
        lcd.print(soil);
        lcd.print(F("% DS:"));
        lcd.print(ds_temp, 1);
        lcd.print(F("C"));

        // Serial output
        if (dht11Valid) {
          Serial.print(F("DHT11: "));
          Serial.print(dht.t11, 1);
          Serial.print(F("C H: "));
          Serial.print(dht.h11, 0);
          Serial.println(F("%"));
        } else {
          Serial.println(F("DHT11: ERR"));
        }
        
        if (dht22Valid) {
          Serial.print(F("DHT22: "));
          Serial.print(dht.t22, 1);
          Serial.print(F("C H: "));
          Serial.print(dht.h22, 0);
          Serial.println(F("%"));
        } else {
          Serial.println(F("DHT22: ERR"));
        }
        
        Serial.print(F("DS:   "));
        Serial.print(ds_temp, 1);
        Serial.print(F("C Soil:"));
        Serial.print(soil);
        Serial.print(F("% WiFi:"));
        Serial.println(wifiConnected ? F("OK") : F("NO"));

        // Create JSON payload
        String payload = createDataPayload(dht, ds_temp, soil, currentTimestamp);

        // Send data to Firebase
        if (wifiConnected && fbManager.sendData(payload, currentTimestamp)) {
          Serial.println(F("Data sent to Firebase successfully!"));
        } else if (!wifiConnected) {
          Serial.println(F("WiFi not connected - data not sent"));
        } else {
          Serial.println(F("Failed to send data to Firebase."));
        }

        Serial.println(F("------------------"));
    }

    // At the end of every successful loop iteration, reset the WDT
    esp_task_wdt_reset();
    delay(3500); // Wait for the next reading
}
