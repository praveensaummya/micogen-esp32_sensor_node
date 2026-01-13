#ifndef MQTT_CLIENT_PICO_H
#define MQTT_CLIENT_PICO_H

#include <Arduino.h>
#include <PicoMQTT.h>
#include "sensor_data.h"
#include "mqtt_config.h"
#include "config.h"

/**
 * @brief PicoMQTT-based MQTT Client class for the sensor ESP32
 * @details Manages MQTT client functionality using PicoMQTT library for sending sensor data
 */
class PicoMQTTClient {
private:
    bool isInitialized;
    bool isConnected;
    unsigned long lastConnectTime;
    unsigned long lastPublishTime;
    unsigned long lastReconnectAttempt;
    unsigned long invalidDataCount;
    unsigned long lastInvalidDataTime;
    
    // Connection settings
    String brokerIp;
    uint16_t brokerPort;
    String clientId;
    String username;
    String password;
    
    // PicoMQTT client instance
    PicoMQTT::Client mqtt;
    
    // Internal methods
    void publishConnectedStatus();
    bool validateSensorData(const sensor_data_t& data);
    
public:
    PicoMQTTClient();
    
    /**
     * @brief Initialize PicoMQTT client
     * @param brokerIp IP address of MQTT broker
     * @param brokerPort Port of MQTT broker
     * @param clientId Client ID for this device
     * @param username Username for authentication
     * @param password Password for authentication
     * @return true if initialization successful, false otherwise
     */
    bool initialize(const String& brokerIp, uint16_t brokerPort, 
                   const String& clientId, const String& username, 
                   const String& password);
    
    /**
     * @brief Update PicoMQTT client (handle connections, publishing, etc.)
     */
    void update();
    
    /**
     * @brief Check if PicoMQTT client is connected
     * @return true if connected, false otherwise
     */
    bool isConnectedToBroker() const;
    
    /**
     * @brief Get connection status string
     * @return Status information string
     */
    String getStatusString() const;
    
    /**
     * @brief Publish sensor data to MQTT broker
     * @param sensorData Sensor data to publish
     * @return true if publish successful, false otherwise
     */
    bool publishSensorData(const sensor_data_t& sensorData);
    
    /**
     * @brief Get the current connection status
     * @return true if connected, false otherwise
     */
    bool isReady() const;
    
    /**
     * @brief Get the PicoMQTT client instance
     * @return Reference to PicoMQTT::Client
     */
    PicoMQTT::Client& getClient();
    
    /**
     * @brief Get the expected data structure size
     * @return size in bytes
     */
    size_t getExpectedDataSize() const;
    
    /**
     * @brief Check and fix connection issues
     * @return true if connection is healthy
     */
    bool checkAndFixConnection();
    
    /**
     * @brief Connect to the MQTT broker
     */
    void connectToBroker();
     
    /**
     * @brief Publish a system status message
     * @param status Status message
     */
    void publishSystemStatus(const String& status);
    
    /**
     * @brief Get the last connection time
     * @return Last connection timestamp
     */
    unsigned long getLastConnectTime() const;
    
    /**
     * @brief Get the last publish time
     * @return Last publish timestamp
     */
    unsigned long getLastPublishTime() const;
    
    /**
     * @brief Get the client ID
     * @return Client ID string
     */
    String getClientId() const;
    
    /**
     * @brief Get the broker IP
     * @return Broker IP string
     */
    String getBrokerIp() const;
    
    /**
     * @brief Get the broker port
     * @return Broker port number
     */
    uint16_t getBrokerPort() const;
};

#endif // MQTT_CLIENT_PICO_H