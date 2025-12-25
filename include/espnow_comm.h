#ifndef ESPNOW_COMM_H
#define ESPNOW_COMM_H

#include <Arduino.h>
#include <esp_now.h>
#include <WiFi.h>
#include "config.h"

// Structure to match the data format expected by ESP32#2
typedef struct sensor_data_struct {
    unsigned long timestamp;
    float temperature;
    float humidity;
    float soil_moisture;
    float ds18b20_temp;
    uint16_t ens_tvoc;
    uint16_t ens_eco2;
    uint8_t ens_aqi;
    char status[20]; // Status message
} sensor_data_t;

class ESPNOWComm {
private:
    uint8_t _broadcastAddress[6];
    sensor_data_t _sensorData;
    bool _initialized;
    bool _errorLogged; // Track if initialization error was already logged
    
    // Callback function for sending data
    static void OnDataSent(const uint8_t *mac_addr, esp_now_send_status_t status);
    
    // Convert JSON payload to sensor data structure
    sensor_data_t parseSensorData(const String& jsonPayload, unsigned long timestamp);

public:
    ESPNOWComm();
    
    // Initialize ESP-NOW communication
    bool initialize();
    
    // Send sensor data via ESP-NOW
    bool sendSensorData(const String& jsonPayload, unsigned long timestamp);
    
    // Check if ESP-NOW is initialized
    bool isInitialized() const { return _initialized; }
    
    // Get peer information
    void printPeerInfo();
};

#endif // ESPNOW_COMM_H