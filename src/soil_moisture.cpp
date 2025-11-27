#include <Arduino.h>

extern const int SOIL_MOISTURE_PIN;
extern const int DRY_CALIBRATION_VALUE;
extern const int WET_CALIBRATION_VALUE;

int readSoilMoistureData() {
  int rawValue = analogRead(SOIL_MOISTURE_PIN);

  // Notice the order: DRY (high raw, low moisture) -> WET (low raw, high moisture)

  int moisturePercentage = map(
    rawValue,
    DRY_CALIBRATION_VALUE,
    WET_CALIBRATION_VALUE,
    0,
    100
  );

  // Clamp the value: prevents readings outside the calibrated range from displaying
  // values like -5% or 110%.

  if (moisturePercentage > 100) { // Set max to 100%
    moisturePercentage = 100;
  }
  if (moisturePercentage < 0) { // Set min to 0%
    moisturePercentage = 0;
  }
  //Soil Moisture data for Serial monitor
  Serial.print("Soil Moisture (RAW): ");
  Serial.print(rawValue);
  Serial.print(" | Soil Moisture (%): ");
  Serial.print(moisturePercentage);
  Serial.println("%");

  //Soil Moisture data for Serial Plotter output
  Serial.print(rawValue);
  Serial.print(" ");
  Serial.println(moisturePercentage);

  return moisturePercentage;
}
