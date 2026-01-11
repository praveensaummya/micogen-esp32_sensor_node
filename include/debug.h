#ifndef DEBUG_H
#define DEBUG_H

#include <Arduino.h>

// Debug levels
enum DebugLevel {
    DEBUG_ERROR = 0,
    DEBUG_INFO = 1,
    DEBUG_VERBOSE = 2
};

// Debug class to handle all debug output
class Debug {
private:
    static DebugLevel currentLevel;
    
public:
    static void setLevel(DebugLevel level);
    static DebugLevel getLevel();
    
    // System startup and initialization
    static void systemStart();
    static void systemReady();
    static void watchdogEnabled(int timeout);
    
    // Sensor initialization
    static void aht20InitStart();
    static void aht20InitSuccess();
    static void aht20InitFailed();
    static void ens160InitStart(uint8_t address);
    static void ens160ConnectionCheck();
    static void ens160NotDetected();
    static void ens160Detected();
    static void ens160InitAttempt(int attempt, int max);
    static void ens160InitFailed(int max);
    static void ens160InitSuccess();
    
    // Sensor reading and data
    static void sensorReadingStart();
    static void aht21Data(float temp, float humidity, bool valid);
    static void dht22Data(float temp, float humidity, bool valid);
    static void ens160Data(uint16_t tvoc, uint16_t eco2, uint8_t aqi, bool valid);
    static void ds18b20Data(float temp, bool valid);
    static void soilMoistureData(int percentage, bool valid);
    static void ldrData(float lightPercentage, int rawValue, int digitalValue, bool valid);
    static void sensorError(const char* sensorName);
    
    // Serial commands
    static void serialHelp();
    static void unknownCommand(String command);
    
    // General utilities
    static void separator();
    static void error(const char* message);
    static void info(const char* message);
    static void verbose(const char* message);
};

#endif // DEBUG_H