#include "config.h"

// Soil Moisture v2: returns the raw ADC value (no calibration/mapping).
// The ESP32 ADC is 12-bit (0-4095). On the 10-bit scale this sensor is
// documented for: 0 = dry soil, 1023 = saturated soil.
int readSoilMoistureData() {
  int rawValue = analogRead(SOIL_MOISTURE_PIN);
  return rawValue;
}

// Interpret a raw soil moisture reading using the documented ranges:
//   0-200   : Dry soil; time to water.
//   200-400 : Soil is moderately moist.
//   400-600 : Soil is moist; no need to water.
//   600-800 : Soil is quite wet.
//   800-1023: Soil is saturated; no more watering required.
// Raw ESP32 readings (12-bit, 0-4095) are normalized to the 10-bit (0-1023)
// scale these ranges are based on before bucketing.
const char* interpretSoilMoisture(int rawValue) {
  int level = (rawValue * 1023) / 4095; // normalize 12-bit -> 10-bit

  if (level < 200) {
    return "Dry soil - time to water";
  }
  if (level < 400) {
    return "Soil is moderately moist";
  }
  if (level < 600) {
    return "Soil is moist - no need to water";
  }
  if (level < 800) {
    return "Soil is quite wet";
  }
  return "Soil is saturated - no more watering required";
}
