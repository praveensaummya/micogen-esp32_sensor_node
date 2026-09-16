#include "mqtt_client_pico.h"
#include <ArduinoJson.h>
#include <time.h>

PicoMQTTClient::PicoMQTTClient()
    : mqtt(), isInitialized(false), isConnected(false),
      lastConnectTime(0), lastPublishTime(0), lastReconnectAttempt(0),
      invalidDataCount(0), lastInvalidDataTime(0) {
    brokerIp = MQTT_BROKER_IP;
    brokerPort = MQTT_BROKER_PORT;
    clientId = MQTT_CLIENT_ID_SENSOR;
    username = MQTT_USERNAME;
    password = MQTT_PASSWORD;
}

bool PicoMQTTClient::initialize(const String& brokerIp, uint16_t brokerPort,
                               const String& clientId, const String& username,
                               const String& password) {
    if (isInitialized) {
        Serial.println("PicoMQTT Client already initialized");
        return true;
    }
    
    Serial.println("Initializing PicoMQTT Client...");
    Serial.printf("Broker: %s:%d\n", brokerIp.c_str(), brokerPort);
    Serial.printf("Client ID: %s\n", clientId.c_str());
    
    // Store connection settings
    this->brokerIp = brokerIp;
    this->brokerPort = brokerPort;
    this->clientId = clientId;
    this->username = username;
    this->password = password;
    
    // Configure WiFi mode for MQTT (STA mode for connecting to network)
    WiFi.mode(WIFI_STA);
    
    // Set up PicoMQTT client
    mqtt.host = brokerIp;
    mqtt.port = brokerPort;
    mqtt.client_id = clientId;
    mqtt.username = username;
    mqtt.password = password;
    
    // Set up callbacks
    mqtt.connected_callback = [this]() {
        Serial.println("✅ PicoMQTT Connected to broker!");
        Serial.printf("Client ID: %s\n", this->clientId.c_str());
        isConnected = true;
        lastConnectTime = millis();
        publishConnectedStatus();
    };
    
    mqtt.disconnected_callback = [this]() {
        Serial.println("PicoMQTT Disconnected");
        isConnected = false;
    };
    
    mqtt.connection_failure_callback = [this]() {
        Serial.println("❌ PicoMQTT Connection Failed!");
        Serial.println("Check broker IP, credentials, and network connection");
        isConnected = false;
    };
    
    // Set up will message
    mqtt.will.topic = "mushroom_farm/sensors/status";
    mqtt.will.payload = "disconnected";
    mqtt.will.qos = 1;
    mqtt.will.retain = true;
    
    isInitialized = true;
    Serial.println("PicoMQTT Client initialized successfully");
    
    return true;
}

void PicoMQTTClient::update() {
    if (!isInitialized) {
        return;
    }
    
    // Call PicoMQTT loop to handle connections and messages
    mqtt.loop();
    
    // Handle reconnection logic
    if (!isConnected && (millis() - lastReconnectAttempt > MQTT_RECONNECT_DELAY)) {
        Serial.println("Attempting to reconnect to MQTT broker...");
        connectToBroker();
        lastReconnectAttempt = millis();
    }
    
    // Publish system status periodically
    if (isConnected && (millis() - lastPublishTime > MQTT_PUBLISH_INTERVAL)) {
        publishConnectedStatus();
        lastPublishTime = millis();
    }
}

bool PicoMQTTClient::isConnectedToBroker() const {
    return isConnected;
}

String PicoMQTTClient::getStatusString() const {
    String status = "=== PicoMQTT Client Status ===\n";
    status += "Initialized: " + String(isInitialized ? "Yes" : "No") + "\n";
    status += "Connected: " + String(isConnected ? "Yes" : "No") + "\n";
    status += "Client ID: " + clientId + "\n";
    status += "Broker: " + brokerIp + ":" + String(brokerPort) + "\n";
    status += "Username: " + username + "\n";
    status += "Last Connect: " + String(lastConnectTime) + "ms\n";
    status += "Last Publish: " + String(lastPublishTime) + "ms\n";
    status += "Last Reconnect Attempt: " + String(lastReconnectAttempt) + "ms\n";
    status += "Invalid Data Count: " + String(invalidDataCount) + "\n";
    return status;
}

bool PicoMQTTClient::publishSensorData(const sensor_data_t& sensorData) {
    if (!isConnected) {
        Serial.println("❌ MQTT not connected, cannot publish data");
        return false;
    }
    
    // Validate sensor data
    if (!validateSensorData(sensorData)) {
        invalidDataCount++;
        unsigned long currentTime = millis();
        if (currentTime - lastInvalidDataTime > 5000) {
            Serial.printf("❌ Invalid sensor data, not publishing (count: %lu)\n", invalidDataCount);
            lastInvalidDataTime = currentTime;
        } else {
            Serial.print(".");
        }
        return false;
    }
    
    // Reset invalid data counter if data is valid
    if (invalidDataCount > 0) {
        Serial.printf("\n✅ Valid sensor data received after %lu invalid attempts\n", invalidDataCount);
        invalidDataCount = 0;
    }
    
    // Create JSON payload using ArduinoJson
    StaticJsonDocument<512> doc;
    doc["timestamp"] = sensorData.timestamp;
    doc["aht21"]["temperature"] = sensorData.aht21_temperature;
    doc["aht21"]["humidity"] = sensorData.aht21_humidity;
    doc["aht21"]["valid"] = sensorData.aht21_valid;
    doc["dht22"]["temperature"] = sensorData.dht22_temperature;
    doc["dht22"]["humidity"] = sensorData.dht22_humidity;
    doc["dht22"]["valid"] = sensorData.dht22_valid;
    doc["soil_moisture"] = sensorData.soil_moisture;
    doc["ds18b20_temp"] = sensorData.ds18b20_temp;
    doc["ens"]["tvoc"] = sensorData.ens_tvoc;
    doc["ens"]["eco2"] = sensorData.ens_eco2;
    doc["ens"]["aqi"] = sensorData.ens_aqi;
    // LDR v2: raw ADC value + derived light % (digital 0/1 was removed).
    doc["ldr"]["light_percentage"] = sensorData.ldr_light_percentage;
    doc["ldr"]["raw_value"] = sensorData.ldr_raw_value;
    doc["status"] = sensorData.status;
    
    // Serialize JSON
    String payload;
    serializeJson(doc, payload);
    
    // Log payload for debugging
    Serial.println("Publishing sensor data to MQTT...");
    Serial.printf("Topic: %s\n", MQTT_TOPIC_SENSORS_DATA);
    Serial.printf("Payload: %s\n", payload.c_str());
    
    // Publish to MQTT using PicoMQTT
    // QoS 1 (at-least-once) per the documented F1 contract in FINDINGS.md.
    bool success = mqtt.publish(MQTT_TOPIC_SENSORS_DATA, payload.c_str(), 1);
    
    if (success) {
        lastPublishTime = millis();
        Serial.println("✅ Sensor data published to MQTT");
    } else {
        Serial.println("❌ Failed to publish sensor data to MQTT");
        Serial.println("Check MQTT connection and broker status");
    }
    
    return success;
}

bool PicoMQTTClient::isReady() const {
    return isInitialized && isConnected;
}

PicoMQTT::Client& PicoMQTTClient::getClient() {
    return mqtt;
}

size_t PicoMQTTClient::getExpectedDataSize() const {
    return sizeof(sensor_data_t);
}

bool PicoMQTTClient::checkAndFixConnection() {
    if (!isConnected) {
        Serial.println("Checking and fixing MQTT connection...");
        connectToBroker();
        return false;
    }
    Serial.println("MQTT connection is healthy");
    return true;
}

void PicoMQTTClient::publishConnectedStatus() {
    if (!isConnected) {
        Serial.println("❌ MQTT not connected, cannot publish system status");
        return;
    }
    
    // Plain-text heartbeat on sensors/status (retained, QoS 1) so it overwrites
    // the retained LWT "disconnected" as soon as we connect. The brain's
    // node_status expects exactly this topic + payload (connected/disconnected).
    if (!mqtt.publish(MQTT_TOPIC_SENSORS_STATUS, "connected", 1, true)) {
        Serial.println("❌ Failed to publish sensors/status heartbeat");
    }

    StaticJsonDocument<256> doc;
    doc["status"] = "connected";
    doc["client_id"] = clientId;
    doc["timestamp"] = getMqttTimestamp();
    
    String payload;
    serializeJson(doc, payload);
    
    // Log payload for debugging
    Serial.println("Publishing system status to MQTT...");
    Serial.printf("Topic: %s\n", MQTT_TOPIC_SYSTEM_STATUS);
    Serial.printf("Status: connected\n");
    
    // Publish using PicoMQTT
    bool success = mqtt.publish(MQTT_TOPIC_SYSTEM_STATUS, payload.c_str());
    
    if (success) {
        Serial.println("✅ System status published to MQTT");
    } else {
        Serial.println("❌ Failed to publish system status to MQTT");
    }
}

void PicoMQTTClient::publishSystemStatus(const String& status) {
    if (!isConnected) {
        Serial.println("❌ MQTT not connected, cannot publish system status");
        return;
    }
    
    StaticJsonDocument<256> doc;
    doc["status"] = status;
    doc["client_id"] = clientId;
    doc["timestamp"] = getMqttTimestamp();
    
    String payload;
    serializeJson(doc, payload);
    
    // Log payload for debugging
    Serial.println("Publishing system status to MQTT...");
    Serial.printf("Topic: %s\n", MQTT_TOPIC_SYSTEM_STATUS);
    Serial.printf("Status: %s\n", status.c_str());
    
    // Publish using PicoMQTT
    bool success = mqtt.publish(MQTT_TOPIC_SYSTEM_STATUS, payload.c_str());
    
    if (success) {
        Serial.println("✅ System status published to MQTT");
    } else {
        Serial.println("❌ Failed to publish system status to MQTT");
    }
}

unsigned long PicoMQTTClient::getLastConnectTime() const {
    return lastConnectTime;
}

unsigned long PicoMQTTClient::getLastPublishTime() const {
    return lastPublishTime;
}

String PicoMQTTClient::getClientId() const {
    return clientId;
}

String PicoMQTTClient::getBrokerIp() const {
    return brokerIp;
}

uint16_t PicoMQTTClient::getBrokerPort() const {
    return brokerPort;
}

void PicoMQTTClient::connectToBroker() {
    Serial.println("Connecting to MQTT broker...");
    Serial.printf("Broker: %s:%d\n", brokerIp.c_str(), brokerPort);
    Serial.printf("Client ID: %s\n", clientId.c_str());
    Serial.printf("Username: %s\n", username.c_str());
    
    // Connect using PicoMQTT
    bool connected = mqtt.connect(
        brokerIp.c_str(), brokerPort,
        clientId.c_str(), username.c_str(), password.c_str()
    );
    
    if (connected) {
        Serial.println("✅ PicoMQTT Connected successfully");
        isConnected = true;
        lastConnectTime = millis();
        publishConnectedStatus();
    } else {
        Serial.println("❌ PicoMQTT Connection failed");
        Serial.println("Check broker IP, credentials, and network connection");
        isConnected = false;
    }
}

bool PicoMQTTClient::validateSensorData(const sensor_data_t& data) {
    // Per-sensor validation: one failing sensor must NOT block the whole
    // payload. Fields flagged invalid are skipped here (main.cpp zeroes them
    // and clears the matching valid flag, so NaN / 255.0 (AHTXX_ERROR) error
    // codes never reach the JSON payload).
    if (data.aht21_valid) {
        if (isnan(data.aht21_temperature) || data.aht21_temperature < -40.0f || data.aht21_temperature > 85.0f) {
            Serial.printf("Invalid AHT21 temperature: %.2f\n", data.aht21_temperature);
            return false;
        }
        if (isnan(data.aht21_humidity) || data.aht21_humidity < 0.0f || data.aht21_humidity > 100.0f) {
            Serial.printf("Invalid AHT21 humidity: %.2f\n", data.aht21_humidity);
            return false;
        }
    }
    if (data.dht22_valid) {
        if (isnan(data.dht22_temperature) || data.dht22_temperature < -40.0f || data.dht22_temperature > 85.0f) {
            Serial.printf("Invalid DHT22 temperature: %.2f\n", data.dht22_temperature);
            return false;
        }
        if (isnan(data.dht22_humidity) || data.dht22_humidity < 0.0f || data.dht22_humidity > 100.0f) {
            Serial.printf("Invalid DHT22 humidity: %.2f\n", data.dht22_humidity);
            return false;
        }
    }
    // Soil Moisture v2 reports the raw ADC value (0-4095 on the ESP32 12-bit
    // ADC), not a calibrated percentage.
    if (data.soil_moisture < 0.0f || data.soil_moisture > 4095.0f) {
        Serial.printf("Invalid soil moisture: %.2f\n", data.soil_moisture);
        return false;
    }
    // DS18B20: the driver returns either a real reading (-55..125) or the
    // documented disconnect sentinel -999.0 - both are publishable.
    if (data.ds18b20_temp != -999.0f &&
        (data.ds18b20_temp < -55.0f || data.ds18b20_temp > 125.0f)) {
        Serial.printf("Invalid DS18B20 temperature: %.2f\n", data.ds18b20_temp);
        return false;
    }

    return true;
}