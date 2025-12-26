#include "espnow_comm.h"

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
    
    // Small delay to ensure WiFi interface is properly initialized
    delay(100);
    
    // Initialize ESP-NOW
    if (esp_now_init() != ESP_OK) {
        Serial.println("Error initializing ESP-NOW");
        return false;
    }
    
    // Register callback function
    esp_now_register_send_cb(OnDataSent);
    
    // Register peer
    esp_now_peer_info_t peerInfo;
    memset(&peerInfo, 0, sizeof(peerInfo));
    memcpy(peerInfo.peer_addr, _broadcastAddress, 6);
    peerInfo.channel = 0;  // Use current channel (0 = use current WiFi channel)
    peerInfo.encrypt = false; // No encryption
    
    // Add peer with error handling
    esp_err_t peerResult = esp_now_add_peer(&peerInfo);
    if (peerResult != ESP_OK) {
        Serial.print("Failed to add peer. Error: ");
        Serial.println(peerResult);
        
        // Try alternative initialization sequence
        Serial.println("Retrying with alternative method...");
        
        // Clear any existing peers first
        esp_now_del_peer(_broadcastAddress);
        delay(100);
        
        // Retry adding peer
        peerResult = esp_now_add_peer(&peerInfo);
        if (peerResult != ESP_OK) {
            Serial.print("Failed to add peer on retry. Error: ");
            Serial.println(peerResult);
            return false;
        }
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

bool ESPNOWComm::sendSensorData(const sensor_data_t& sensorData) {
    if (!_initialized) {
        // Only print error message once
        if (!_errorLogged) {
            Serial.println("ESP-NOW not initialized - please check ESP32#2 is running and MAC address is correct");
            _errorLogged = true;
        }
        return false;
    }
    
    Serial.println("Preparing ESP-NOW transmission...");
    
    // Send data via ESP-NOW (direct binary transmission)
    esp_err_t result = esp_now_send(_broadcastAddress, (uint8_t *) &sensorData, sizeof(sensorData));
    
    if (result == ESP_OK) {
        Serial.println("ESP-NOW data sent successfully");
        Serial.printf("AHT21: T=%.1f°C, H=%.1f%% %s | DHT22: T=%.1f°C, H=%.1f%% %s\n",
                     sensorData.aht21_temperature, sensorData.aht21_humidity,
                     sensorData.aht21_valid ? "OK" : "ERR",
                     sensorData.dht22_temperature, sensorData.dht22_humidity,
                     sensorData.dht22_valid ? "OK" : "ERR");
        Serial.printf("Other: Soil=%d%%, DS18B20=%.1f°C, TVOC=%d, eCO2=%d, AQI=%d, LDR=%.1f%%\n",
                     (int)sensorData.soil_moisture, sensorData.ds18b20_temp,
                     sensorData.ens_tvoc, sensorData.ens_eco2,
                     sensorData.ens_aqi, sensorData.ldr_light_percentage);
        return true;
    } else {
        Serial.println("Error sending ESP-NOW data");
        Serial.printf("Error code: %d\n", result);
        return false;
    }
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