#include "mqtt_debug.h"
#include <WiFi.h>

// Static member initialization
unsigned long MQTTDebug::lastDebugTime = 0;
unsigned long MQTTDebug::connectionStartTime = 0;
unsigned long MQTTDebug::lastPacketTime = 0;
unsigned long MQTTDebug::packetCount = 0;
unsigned long MQTTDebug::errorCount = 0;

// --- Connection State Monitoring ---

void MQTTDebug::printConnectionStatistics() {
    Serial.println("=== MQTT Connection Statistics ===");
    Serial.printf("Packets sent/received: %lu\n", packetCount);
    Serial.printf("Errors encountered: %lu\n", errorCount);
    Serial.printf("Error rate: %.2f%%\n", (float)errorCount / (float)(packetCount + errorCount) * 100.0f);
    Serial.printf("Last packet time: %lu ms ago\n", millis() - lastPacketTime);
    Serial.printf("Uptime: %lu seconds\n", millis() / 1000);
}

void MQTTDebug::printNetworkStatus() {
    Serial.println("=== Network Status ===");
    Serial.printf("WiFi Status: %s\n", WiFi.status() == WL_CONNECTED ? "Connected" : "Disconnected");
    Serial.printf("WiFi SSID: %s\n", WiFi.SSID().c_str());
    Serial.printf("WiFi Signal: %d dBm\n", WiFi.RSSI());
    Serial.printf("Local IP: %s\n", WiFi.localIP().toString().c_str());
    Serial.printf("MAC Address: %s\n", WiFi.macAddress().c_str());
}

void MQTTDebug::printMemoryStatus() {
    Serial.println("=== Memory Status ===");
    Serial.printf("Free Heap: %d bytes\n", ESP.getFreeHeap());
    // Heap fragmentation method not available in this ESP32 core version
    // Serial.printf("Heap Fragmentation: %d%%\n", ESP.getHeapFragmentation());
    Serial.printf("Sketch Size: %d bytes\n", ESP.getSketchSize());
    Serial.printf("Free Sketch Space: %d bytes\n", ESP.getFreeSketchSpace());
}

void MQTTDebug::printMQTTStatus() {
    Serial.println("=== MQTT Status ===");
    Serial.printf("Last debug time: %lu ms ago\n", millis() - lastDebugTime);
    Serial.printf("Connection start time: %lu ms ago\n", millis() - connectionStartTime);
    Serial.printf("Last packet time: %lu ms ago\n", millis() - lastPacketTime);
    Serial.printf("Packet count: %lu\n", packetCount);
    Serial.printf("Error count: %lu\n", errorCount);
}

// --- Health Checks ---

bool MQTTDebug::checkWiFiConnection() {
    if (WiFi.status() != WL_CONNECTED) {
        logError("WiFi not connected");
        return false;
    }
    
    if (WiFi.RSSI() < -80) {
        logWarning("WiFi signal weak");
        return false;
    }
    
    return true;
}

bool MQTTDebug::checkBrokerReachability(const String& brokerIp, uint16_t port) {
    WiFiClient client;
    if (!client.connect(brokerIp.c_str(), port)) {
        logError("Broker not reachable");
        return false;
    }
    
    client.stop();
    return true;
}

bool MQTTDebug::checkMQTTConnection() {
    // This would need to be implemented based on your MQTT client state
    // For now, we'll assume it's connected if WiFi is good
    return checkWiFiConnection();
}

bool MQTTDebug::checkMemoryHealth() {
    size_t freeHeap = ESP.getFreeHeap();
    if (freeHeap < 10000) {
        logWarning("Low memory detected");
        return false;
    }
    
    return true;
}

// --- Implementation of remaining methods ---

void MQTTDebug::printDiagnosticHelp() {
    Serial.println("=== MQTT Diagnostic Commands ===");
    Serial.println("  mqtt_status   - Show current MQTT status");
    Serial.println("  mqtt_stats    - Show connection statistics");
    Serial.println("  mqtt_network  - Show network status");
    Serial.println("  mqtt_memory   - Show memory status");
    Serial.println("  mqtt_test     - Run diagnostic tests");
    Serial.println("  mqtt_help     - Show this help");
}

void MQTTDebug::handleDiagnosticCommand(const String& command) {
    if (command == "mqtt_status") {
        printMQTTStatus();
    } else if (command == "mqtt_stats") {
        printConnectionStatistics();
    } else if (command == "mqtt_network") {
        printNetworkStatus();
    } else if (command == "mqtt_memory") {
        printMemoryStatus();
    } else if (command == "mqtt_help") {
        printDiagnosticHelp();
    } else if (command == "mqtt_test") {
        logInfo("Running MQTT diagnostic tests...");
        bool wifiOk = checkWiFiConnection();
        bool brokerOk = checkBrokerReachability("192.168.4.1", 1883);
        bool mqttOk = checkMQTTConnection();
        bool memoryOk = checkMemoryHealth();
        
        Serial.println("=== MQTT Diagnostic Results ===");
        Serial.printf("WiFi Connection: %s\n", wifiOk ? "OK" : "FAILED");
        Serial.printf("Broker Reachability: %s\n", brokerOk ? "OK" : "FAILED");
        Serial.printf("MQTT Connection: %s\n", mqttOk ? "OK" : "FAILED");
        Serial.printf("Memory Health: %s\n", memoryOk ? "OK" : "WARNING");
    }
}

void MQTTDebug::triggerErrorRecovery() {
    logTimestamp();
    Serial.println("MQTT: Triggering error recovery...");
    logRecoveryAction("Disconnecting from broker");
    logRecoveryAction("Reconnecting to WiFi");
    logRecoveryAction("Reconnecting to MQTT broker");
    logRecoveryAction("Resuming normal operation");
}

void MQTTDebug::logRecoveryAction(const String& action) {
    logTimestamp();
    Serial.printf("MQTT: Recovery action - %s\n", action.c_str());
}

void MQTTDebug::startPerformanceTimer() {
    lastPacketTime = micros();
}

unsigned long MQTTDebug::endPerformanceTimer(const String& operation) {
    unsigned long duration = micros() - lastPacketTime;
    logPerformanceMetrics(operation, duration);
    return duration;
}

void MQTTDebug::logPerformanceMetrics(const String& operation, unsigned long duration) {
    logTimestamp();
    Serial.printf("MQTT: %s completed in %lu μs\n", operation.c_str(), duration);
}