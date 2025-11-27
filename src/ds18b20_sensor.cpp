#include <OneWire.h>
#include <DallasTemperature.h>
#include <Arduino.h>

extern OneWire oneWire;
extern DallasTemperature ds18b20_sensor;

float readDs18B20Data(bool isSetup) {
  if (isSetup) {
    ds18b20_sensor.begin();
    Serial.print("Found ");
    Serial.print(ds18b20_sensor.getDeviceCount(), DEC);
    Serial.println(" DS18B20 sensors.");
    return 0.0;
  }

  ds18b20_sensor.requestTemperatures();
  float tempC = ds18b20_sensor.getTempCByIndex(0);

  if (tempC != DEVICE_DISCONNECTED_C) {
    Serial.print("DS18B20 Temperature: ");
    Serial.print(tempC);
    Serial.println("°C");
    return tempC;
  } else {
    Serial.println("Failed to read from DS18B20 sensor!");
    return -999.0; // Error value
  }
}