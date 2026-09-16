#ifndef MQTT_CONFIG_H
#define MQTT_CONFIG_H

#include <Arduino.h>

// --- MQTT CONFIGURATION ---
// MQTT broker settings for the main ESP32
#include "secrets.h"   // MQTT_BROKER_SSID/PASSWORD (farm AP), MQTT_USERNAME,
                       // MQTT_PASSWORD - gitignored, see include/secrets_template.h
#define MQTT_BROKER_IP "192.168.4.1"  // Static softAP IP of the brain hub; assigned
                                      // by the ESP32 when its softAP starts
#define MQTT_BROKER_PORT 1883
#define MQTT_CLIENT_ID "mushroom_farm_sensor"  // Changed to sensor client ID

// --- MQTT TOPIC DEFINITIONS ---
// Sensor data topics
#define MQTT_TOPIC_SENSORS_DATA "mushroom_farm/sensors/data"
#define MQTT_TOPIC_SENSORS_STATUS "mushroom_farm/sensors/status"

// Relay control topics
#define MQTT_TOPIC_RELAYS_CONTROL "mushroom_farm/relays/control"
#define MQTT_TOPIC_RELAYS_STATUS "mushroom_farm/relays/status"

// System topics
#define MQTT_TOPIC_SYSTEM_STATUS "mushroom_farm/system/status"
#define MQTT_TOPIC_SYSTEM_COMMANDS "mushroom_farm/system/commands"

// --- NTP/TIME CONFIGURATION ---
// The sensor node has no RTC. It syncs its clock over the farm network
// (brain's softAP -> brain's internet uplink) using SNTP via configTime(),
// so 'timestamp' in sensors/data is a real epoch value in seconds.
// If NTP is unreachable (e.g. the brain's uplink is down), timestamps
// fall back to uptime-seconds and should be treated as RELATIVE by
// consumers, not absolute time.
#define NTP_SERVER "pool.ntp.org"
#define GMT_OFFSET 19800            // GMT+5:30 Sri Lanka (5.5 h = 19800 s)
#define DAYLIGHT_OFFSET 0           // No daylight saving time
#define NTP_SYNC_TIMEOUT_MS 10000   // Max time to wait for first NTP sync
#define LOCALTIME_POLL_MS 100       // Short poll timeout for getLocalTime()
                                    // (default is 5000 ms blocking - avoid!)

// --- MQTT QoS LEVELS ---
#define MQTT_QOS_0 0  // At most once
#define MQTT_QOS_1 1  // At least once
#define MQTT_QOS_2 2  // Exactly once

// --- MQTT RETAIN FLAGS ---
#define MQTT_RETAIN_FALSE false
#define MQTT_RETAIN_TRUE true

// --- MQTT CONNECTION SETTINGS ---
#define MQTT_KEEPALIVE 60
#define MQTT_CLEAN_SESSION true
#define MQTT_RECONNECT_DELAY 5000  // 5 seconds

// --- MQTT MESSAGE TIMEOUT ---
#define MQTT_MESSAGE_TIMEOUT 10000  // 10 seconds

// --- MQTT CLIENT CONFIGURATION ---
#define MQTT_BUFFER_SIZE 512
#define MQTT_MAX_TOPIC_LENGTH 64
#define MQTT_MAX_PAYLOAD_LENGTH 256

// --- MQTT RETRY CONFIGURATION ---
#define MQTT_MAX_RETRIES 3
#define MQTT_RETRY_DELAY 2000  // 2 seconds between retries

// --- MQTT DATA PUBLISHING INTERVAL ---
#define MQTT_PUBLISH_INTERVAL 20000  // 20 seconds (matches current ESP-NOW interval)

// --- MQTT CLIENT IDS FOR EACH NODE ---
#define MQTT_CLIENT_ID_MAIN "mushroom_farm_main"
#define MQTT_CLIENT_ID_SENSOR "mushroom_farm_sensor"
#define MQTT_CLIENT_ID_RELAY "mushroom_farm_relay"

// --- MQTT SUBSCRIPTION TOPICS FOR MAIN ESP32 ---
#define MQTT_SUBSCRIBE_TOPICS_COUNT 2
static const char* MQTT_SUBSCRIBE_TOPICS[] = {
    MQTT_TOPIC_SENSORS_DATA,
    MQTT_TOPIC_RELAYS_STATUS
};

// --- MQTT SUBSCRIPTION QOS LEVELS ---
static const int MQTT_SUBSCRIBE_QOS[] = {
    MQTT_QOS_1,  // Sensor data - at least once
    MQTT_QOS_0   // Relay status - at most once
};

// --- HELPER FUNCTIONS ---

/**
 * @brief Get the current timestamp for MQTT messages
 * @return Current timestamp in seconds since epoch
 */
inline unsigned long getMqttTimestamp() {
    time_t now;
    struct tm timeinfo;
    // Short poll: getLocalTime's default 5000 ms block would stall loop() for
    // up to 5 s on every heartbeat while NTP is unreachable.
    if (!getLocalTime(&timeinfo, LOCALTIME_POLL_MS)) {
        return millis() / 1000;  // Fallback to millis if NTP fails
    }
    time(&now);
    return now;
}

/**
 * @brief Get the current timestamp for MQTT messages (millis version)
 * @return Current timestamp in milliseconds
 */
inline unsigned long getMqttTimestampMillis() {
    return millis();
}

/**
 * @brief Get the current timestamp as ISO 8601 string
 * @param buffer Buffer to store the timestamp string
 * @param bufferSize Size of the buffer
 * @return Pointer to the buffer
 */
inline char* getMqttTimestampISO(char* buffer, size_t bufferSize) {
    time_t now;
    struct tm timeinfo;
    if (getLocalTime(&timeinfo)) {
        strftime(buffer, bufferSize, "%Y-%m-%dT%H:%M:%S%z", &timeinfo);
    } else {
        snprintf(buffer, bufferSize, "1970-01-01T00:00:00+0000");
    }
    return buffer;
}

#endif // MQTT_CONFIG_H