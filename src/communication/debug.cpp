#include "debug.h"

// Initialize static member
DebugLevel Debug::currentLevel = DEBUG_INFO;

void Debug::setLevel(DebugLevel level) {
    currentLevel = level;
}

DebugLevel Debug::getLevel() {
    return currentLevel;
}

void Debug::systemStart() {
    Serial.println(F("Mushroom Farm Starting"));
}

void Debug::systemReady() {
    Serial.println(F("System Ready"));
}

void Debug::watchdogEnabled(int timeout) {
    Serial.printf("WDT Enabled with %d second timeout.\n", timeout);
}

void Debug::aht20InitStart() {
    Serial.println(F("Initializing AHT20..."));
}

void Debug::aht20InitSuccess() {
    Serial.println(F("AHT20 OK"));
}

void Debug::aht20InitFailed() {
    Serial.println(F("AHT2x not connected or fail to load calibration coefficient"));
}

void Debug::ens160InitStart(uint8_t address) {
    Serial.println(F("Initializing ENS160..."));
    Serial.printf("I2C Address: 0x%X\n", address);
    Serial.println(F("Starting ENS160.begin()..."));
}

void Debug::ens160ConnectionCheck() {
    Serial.println(F("Checking ENS160 connection..."));
}

void Debug::ens160NotDetected() {
    Serial.println(F("ERROR: ENS160 not detected on I2C bus!"));
    Serial.println(F("Possible issues:"));
    Serial.println(F("1. Check wiring connections"));
    Serial.println(F("2. Verify I2C address (default: 0x52)"));
    Serial.println(F("3. Ensure sensor is powered"));
    Serial.println(F("Continuing without ENS160 sensor..."));
}

void Debug::ens160Detected() {
    Serial.println(F("ENS160 detected on I2C bus"));
}

void Debug::ens160InitAttempt(int attempt, int max) {
    Serial.printf(". Attempt %d/%d\n", attempt, max);
}

void Debug::ens160InitFailed(int max) {
    Serial.println(F("\nERROR: ENS160 initialization failed"));
    Serial.println(F("Continuing without ENS160 sensor..."));
}

void Debug::ens160InitSuccess() {
    Serial.println(F("\nENS160 init success"));
}



void Debug::sensorReadingStart() {
    // This will be used for general sensor reading notifications
}

void Debug::aht21Data(float temp, float humidity, bool valid) {
    if (valid) {
        Serial.print(F("AHT21: "));
        Serial.print(temp, 1);
        Serial.print(F("C H: "));
        Serial.print(humidity, 0);
        Serial.println(F("%"));
    } else {
        Serial.println(F("AHT21: ERR"));
    }
}

void Debug::dht22Data(float temp, float humidity, bool valid) {
    if (valid) {
        Serial.print(F("DHT22: "));
        Serial.print(temp, 1);
        Serial.print(F("C H: "));
        Serial.print(humidity, 0);
        Serial.println(F("%"));
    } else {
        Serial.println(F("DHT22: ERR"));
    }
}

void Debug::ens160Data(uint16_t tvoc, uint16_t eco2, uint8_t aqi, bool valid) {
    if (valid) {
        Serial.print(F("ENS160: TVOC: "));
        Serial.print(tvoc);
        Serial.print(F(" eCO2: "));
        Serial.print(eco2);
        Serial.print(F(" AQI: "));
        Serial.println(aqi);
    } else {
        Serial.println(F("ENS160: ERR"));
    }
}

void Debug::ds18b20Data(float temp, bool valid) {
    Serial.print(F("DS:   "));
    Serial.print(temp, 1);
    Serial.print(F("C"));
}

void Debug::soilMoistureData(int percentage, bool valid) {
    Serial.print(F(" Soil:"));
    Serial.print(percentage);
    Serial.print(F("%"));
}

void Debug::ldrData(float lightPercentage, int rawValue, int digitalValue, bool valid) {
    Serial.print(F(" LDR:"));
    Serial.print(lightPercentage, 0);
    Serial.print(F("% Raw:"));
    Serial.print(rawValue);
    Serial.print(F(" Dig:"));
    Serial.print(digitalValue);
}

void Debug::sensorError(const char* sensorName) {
    Serial.printf("%s: ERR\n", sensorName);
}

void Debug::serialHelp() {
    Serial.println(F("\nAvailable Commands:"));
    Serial.println(F("  Type 'aht21'  - Show AHT21 status and heating info"));
    Serial.println(F("  Type 'cool'   - Power cycle AHT21 to prevent heating"));
    Serial.println(F("  Type 'help'   - Show available commands"));
}

void Debug::unknownCommand(String command) {
    Serial.printf("Unknown command: %s\n", command.c_str());
    Serial.println(F("Type 'help' for available commands."));
}



void Debug::separator() {
    Serial.println(F("------------------"));
}

void Debug::error(const char* message) {
    if (currentLevel >= DEBUG_ERROR) {
        Serial.print(F("ERROR: "));
        Serial.println(message);
    }
}

void Debug::info(const char* message) {
    if (currentLevel >= DEBUG_INFO) {
        Serial.println(message);
    }
}

void Debug::verbose(const char* message) {
    if (currentLevel >= DEBUG_VERBOSE) {
        Serial.println(message);
    }
}