#include "espnow_comm.h"
#include <ArduinoJson.h>

ESPNOWComm::ESPNOWComm() : _initialized(false), _errorLogged(false) {
    // Convert MAC address from string format to byte array
    String macString = String(ESP32_2_MAC);
    int macValues[6];
    int macIndex = 0;
    
    // Parse MAC address string
    char macChars[18];
    macString.toCharArray(macChars, 18);
    
    char* token = strtok(macChars, ":");
    while (token != nullptr && macIndex < 6) {
        macValues[macIndex++] = strtol(token, nullptr, 16);
        token = strtok(nullptr, ":");
    }
    
    // Convert to uint8_t array
    for (int i = 0; i < 6; i++) {
        _broadcastAddress[i] = (uint8_t)macValues[i];
    }
}

bool ESPNOWComm::initialize() {
    Serial.println("Initializing ESP-NOW communication...");
    
    // ESP-NOW works independently of WiFi, but we need to set WiFi mode
    // to STA mode (even without WiFi connection) for ESP-NOW to work
    WiFi.mode(WIFI_STA);
    
    // Disconnect from WiFi if connected (ESP-NOW works better without WiFi connection)
    WiFi.disconnect();
    
    // Initialize ESP-NOW
    if (esp_now_init() != ESP_OK) {
        Serial.println("Error initializing ESP-NOW");
        return false;
    }
    
    // Register callback function
    esp_now_register_send_cb(OnDataSent);
    
    // Register peer
    esp_now_peer_info_t peerInfo;
    memcpy(peerInfo.peer_addr, _broadcastAddress, 6);
    peerInfo.channel = 0;  // Use current channel
    peerInfo.encrypt = false; // No encryption
    
    if (esp_now_add_peer(&peerInfo) != ESP_OK) {
        Serial.println("Failed to add peer");
        return false;
    }
    
    _initialized = true;
    _errorLogged = false; // Reset error logging state
    Serial.println("ESP-NOW initialized successfully");
    printPeerInfo();
    
    return true;
}

void ESPNOWComm::OnDataSent(const uint8_t *mac_addr, esp_now_send_status_t status) {
    Serial.print("Last Packet Status: ");
    Serial.println(status == ESP_NOW_SEND_SUCCESS ? "Delivery Success" : "Delivery Fail");
}

bool ESPNOWComm::sendSensorData(const String& jsonPayload, unsigned long timestamp) {
    if (!_initialized) {
        // Only print error message once
        if (!_errorLogged) {
            Serial.println("ESP-NOW not initialized - please check ESP32#2 is running and MAC address is correct");
            _errorLogged = true;
        }
        return false;
    }
    
    Serial.println("Preparing ESP-NOW transmission...");
    
    // Parse JSON and convert to sensor data structure
    _sensorData = parseSensorData(jsonPayload, timestamp);
    
    // Send data via ESP-NOW
    esp_err_t result = esp_now_send(_broadcastAddress, (uint8_t *) &_sensorData, sizeof(_sensorData));
    
    if (result == ESP_OK) {
        Serial.println("ESP-NOW data sent successfully");
        return true;
    } else {
        Serial.println("Error sending ESP-NOW data");
        Serial.printf("Error code: %d\n", result);
        return false;
    }
}

sensor_data_t ESPNOWComm::parseSensorData(const String& jsonPayload, unsigned long timestamp) {
    sensor_data_t data;
    
    // Initialize with default values
    memset(&data, 0, sizeof(data));
    data.timestamp = timestamp;
    strcpy(data.status, "OK");
    
    // Parse JSON payload
    JsonDocument doc;
    deserializeJson(doc, jsonPayload);
    
    // Extract sensor data from JSON
    if (!doc["temperature"].isNull()) {
        data.temperature = doc["temperature"];
    } else {
        data.temperature = -999.0f; // Invalid value
    }
    
    if (!doc["humidity"].isNull()) {
        data.humidity = doc["humidity"];
    } else {
        data.humidity = -999.0f;
    }
    
    if (!doc["soilMoisture"].isNull()) {
        data.soil_moisture = doc["soilMoisture"];
    } else {
        data.soil_moisture = -1;
    }
    
    if (!doc["ds18b20_temperature"].isNull()) {
        data.ds18b20_temp = doc["ds18b20_temperature"];
    } else {
        data.ds18b20_temp = -999.0f;
    }
    
    if (!doc["tvoc"].isNull()) {
        data.ens_tvoc = doc["tvoc"];
    } else {
        data.ens_tvoc = 0;
    }
    
    if (!doc["co2"].isNull()) {
        data.ens_eco2 = doc["co2"];
    } else {
        data.ens_eco2 = 0;
    }
    
    if (!doc["airQuality"].isNull()) {
        data.ens_aqi = doc["airQuality"];
    } else {
        data.ens_aqi = 0;
    }
    
    Serial.printf("Parsed sensor data - Temp: %.1f, Humidity: %.1f, Soil: %d\n", 
                  data.temperature, data.humidity, data.soil_moisture);
    
    return data;
}

void ESPNOWComm::printPeerInfo() {
    Serial.println("=== ESP-NOW Peer Information ===");
    Serial.print("Target MAC Address: ");
    for (int i = 0; i < 6; i++) {
        Serial.printf("%02X", _broadcastAddress[i]);
        if (i < 5) Serial.print(":");
    }
    Serial.println();
    Serial.print("Local MAC Address: ");
    Serial.println(WiFi.macAddress());
    Serial.println("================================");
}