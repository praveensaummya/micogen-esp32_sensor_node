/**
 * @file test_pico_mqtt.cpp
 * @brief Test file for PicoMQTT implementation
 * @details This file contains basic tests to verify PicoMQTT functionality
 */

#include <Arduino.h>
#include <PicoMQTT.h>
#include <ArduinoJson.h>

// Test configuration
#define TEST_BROKER_IP "broker.hivemq.com"
#define TEST_BROKER_PORT 1883
#define TEST_CLIENT_ID "test_pico_mqtt_client"
#define TEST_TOPIC "test/pico/mqtt"

// Test PicoMQTT Client
PicoMQTT::Client testMqttClient;

void setup() {
    Serial.begin(115200);
    Serial.println("=== PicoMQTT Test Setup ===");
    
    // Configure WiFi
    WiFi.mode(WIFI_STA);
    WiFi.begin("your_wifi_ssid", "your_wifi_password");
    
    while (WiFi.status() != WL_CONNECTED) {
        delay(1000);
        Serial.println("Connecting to WiFi...");
    }
    
    Serial.println("WiFi Connected!");
    
    // Initialize PicoMQTT client
    testMqttClient.host = TEST_BROKER_IP;
    testMqttClient.port = TEST_BROKER_PORT;
    testMqttClient.client_id = TEST_CLIENT_ID;
    
    // Set up callbacks
    testMqttClient.connected_callback = []() {
        Serial.println("✅ PicoMQTT Connected!");
    };
    
    testMqttClient.disconnected_callback = []() {
        Serial.println("❌ PicoMQTT Disconnected!");
    };
    
    testMqttClient.connection_failure_callback = []() {
        Serial.println("❌ PicoMQTT Connection Failed!");
    };
    
    // Subscribe to test topic
    testMqttClient.subscribe(TEST_TOPIC, [](const char* topic, const char* payload) {
        Serial.printf("Received message on topic '%s': %s\n", topic, payload);
    });
    
    // Connect to broker
    Serial.println("Connecting to MQTT broker...");
    bool connected = testMqttClient.connect(
        TEST_BROKER_IP, TEST_BROKER_PORT,
        TEST_CLIENT_ID, nullptr, nullptr
    );
    
    if (connected) {
        Serial.println("✅ PicoMQTT Client Connected Successfully!");
    } else {
        Serial.println("❌ PicoMQTT Client Connection Failed!");
    }
    
    // Test publishing
    delay(2000);
    testPublish();
}

void loop() {
    // Handle MQTT operations
    testMqttClient.loop();
    
    // Test publishing every 10 seconds
    static unsigned long lastPublish = 0;
    if (millis() - lastPublish > 10000) {
        testPublish();
        lastPublish = millis();
    }
}

void testPublish() {
    if (testMqttClient.isConnectedToBroker()) {
        // Create test JSON payload
        StaticJsonDocument<256> doc;
        doc["test"] = "message";
        doc["timestamp"] = millis();
        doc["sensor_data"]["temperature"] = 25.5;
        doc["sensor_data"]["humidity"] = 60.0;
        
        String payload;
        serializeJson(doc, payload);
        
        // Publish test message
        bool success = testMqttClient.publish(TEST_TOPIC, payload.c_str());
        
        if (success) {
            Serial.println("✅ Test message published successfully!");
        } else {
            Serial.println("❌ Failed to publish test message!");
        }
    } else {
        Serial.println("❌ Not connected to MQTT broker!");
    }
}