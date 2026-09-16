#include <Arduino.h>
#include "config.h"

// LDR v2: the raw ADC value is the primary reading (0-4095 on the ESP32
// 12-bit ADC; 0 = bright light, 4095 = dark). A light percentage is derived
// from it; the digital 0/1 comparator output was removed.
static int lastRawValue = 0;
static bool ldrInitialized = false;

// LDR sensor reading function - returns the raw ADC value (0-4095) as float.
// NOTE: This uses ADC1 (GPIO34) to avoid WiFi conflict
// ESP32 ADC2 pins (GPIO0,2,4,12-15,25-27) conflict with WiFi when enabled
float readLDRData(bool isSetup) {
    if (isSetup) {
        // Setup ADC for analog reading
        analogSetAttenuation(ADC_11db);

        // Configure ADC resolution for ESP32
        analogReadResolution(12); // 12-bit resolution (0-4095)

        ldrInitialized = true;
        Serial.println("LDR Sensor initialized on GPIO34 (ADC1)");
        Serial.println("Note: Using ADC1 pins to avoid WiFi conflict");
        return 0.0;
    }

    if (!ldrInitialized) {
        Serial.println("Warning: LDR sensor not initialized!");
        return -1.0;
    }

    // Read analog value from LDR (0-4095, where 0 = bright, 4095 = dark)
    lastRawValue = analogRead(AO_PIN);

    // Check for potential connection issues
    if (lastRawValue >= 4090) {
        Serial.println("Warning: LDR reading maximum value - check wiring to GPIO34");
    }

    return (float)lastRawValue;
}

// Function to get LDR raw value
int getLDRRawValue() {
    return lastRawValue;
}

// LDR light percentage derived from the last raw ADC reading
// (0 = bright -> 100%, 4095 = dark -> 0%; float math, no int map()).
float getLDRLightPercentage() {
    return 100.0f - ((float)lastRawValue / 4095.0f) * 100.0f;
}