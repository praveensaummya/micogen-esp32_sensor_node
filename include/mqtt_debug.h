#ifndef MQTT_DEBUG_H
#define MQTT_DEBUG_H

#include <Arduino.h>

/**
 * @brief Comprehensive MQTT debugging and monitoring tools
 * @details Provides detailed logging, connection monitoring, and diagnostic tools
 */
class MQTTDebug {
private:
    static unsigned long lastDebugTime;
    static unsigned long connectionStartTime;
    static unsigned long lastPacketTime;
    static unsigned long packetCount;
    static unsigned long errorCount;
    
    static void logTimestamp();

public:
    // --- Connection State Monitoring ---
    static void logConnectionAttempt(const String& brokerIp, uint16_t port);
    static void logConnectionSuccess(const String& clientId);
    static void logConnectionFailure(const String& error);
    static void logConnectionLost();
    static void logReconnectionAttempt();
    static void logReconnectionSuccess();
    static void logReconnectionFailure();
    
    // --- Message Flow Monitoring ---
    static void logPublishAttempt(const String& topic, const String& payload);
    static void logPublishSuccess(const String& topic, unsigned long duration);
    static void logPublishFailure(const String& topic, const String& error);
    static void logPublishTimeout(const String& topic);
    static void logAckReceived(uint16_t messageId);
    static void logAckTimeout(uint16_t messageId);
    
    // --- Packet Level Debugging ---
    static void logPacketSent(uint8_t packetType, const String& description);
    static void logPacketReceived(uint8_t packetType, const String& description);
    static void logPacketError(const String& error);
    static void logPacketTimeout(const String& packetType);
    
    // --- Keep-Alive Monitoring ---
    static void logKeepAliveSent();
    static void logKeepAliveReceived();
    static void logKeepAliveTimeout();
    
    // --- System Status ---
    static void logSystemStatus(const String& status);
    static void logError(const String& error);
    static void logWarning(const String& warning);
    static void logInfo(const String& info);
    
    // --- Diagnostic Tools ---
    static void printConnectionStatistics();
    static void printNetworkStatus();
    static void printMemoryStatus();
    static void printMQTTStatus();
    
    // --- Health Checks ---
    static bool checkWiFiConnection();
    static bool checkBrokerReachability(const String& brokerIp, uint16_t port);
    static bool checkMQTTConnection();
    static bool checkMemoryHealth();
    
    // --- Diagnostic Commands ---
    static void handleDiagnosticCommand(const String& command);
    static void printDiagnosticHelp();
    
    // --- Performance Monitoring ---
    static void startPerformanceTimer();
    static unsigned long endPerformanceTimer(const String& operation);
    static void logPerformanceMetrics(const String& operation, unsigned long duration);
    
    // --- Error Recovery ---
    static void triggerErrorRecovery();
    static void logRecoveryAction(const String& action);
};

// --- Inline Helper Functions ---

static void logTimestamp();
static void logConnectionAttempt(const String& brokerIp, uint16_t port);
static void logConnectionSuccess(const String& clientId);
static void logConnectionFailure(const String& error);
static void logConnectionLost();
static void logReconnectionAttempt();
static void logReconnectionSuccess();
static void logReconnectionFailure();
static void logPublishAttempt(const String& topic, const String& payload);
static void logPublishSuccess(const String& topic, unsigned long duration);
static void logPublishFailure(const String& topic, const String& error);
static void logPublishTimeout(const String& topic);
static void logAckReceived(uint16_t messageId);
static void logAckTimeout(uint16_t messageId);
static void logPacketSent(uint8_t packetType, const String& description);
static void logPacketReceived(uint8_t packetType, const String& description);
static void logPacketError(const String& error);
static void logPacketTimeout(const String& packetType);
static void logKeepAliveSent();
static void logKeepAliveReceived();
static void logKeepAliveTimeout();
static void logSystemStatus(const String& status);
static void logError(const String& error);
static void logWarning(const String& warning);
static void logInfo(const String& info);

// --- Diagnostic Commands ---

static void handleDiagnosticCommand(const String& command);
static void printDiagnosticHelp();

// --- Performance Monitoring ---

static void startPerformanceTimer();
static unsigned long endPerformanceTimer(const String& operation);
static void logPerformanceMetrics(const String& operation, unsigned long duration);

// --- Error Recovery ---

static void triggerErrorRecovery();
static void logRecoveryAction(const String& action);

#endif // MQTT_DEBUG_H