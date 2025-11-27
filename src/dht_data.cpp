#include <DHT.h>
#include <Arduino.h>

// --- DATA STRUCTURES ---
struct DhtData {
  float h11, t11, h22, t22;
};

// --- EXTERN DECLARATIONS ---
extern DHT dht11;
extern DHT dht22;


DhtData readDhtData(bool isSetup ) {
  DhtData data = {0, 0, 0, 0};

  if (isSetup) {
    dht11.begin();
    dht22.begin();
    return data;
  }

  // DHT11 Reading
  data.h11 = dht11.readHumidity();
  data.t11 = dht11.readTemperature();

  if (isnan(data.h11) || isnan(data.t11)) {
    Serial.println("Failed to read from DHT11 Sensor!");
  } else {
    Serial.print("DHT11 Humidity: ");
    Serial.print(data.h11);
    Serial.print("% DHT11 Temperature: ");
    Serial.print(data.t11);
    Serial.println("°C");
  }

  // DHT22 Reading
  data.h22 = dht22.readHumidity();
  data.t22 = dht22.readTemperature();

  if (isnan(data.h22) || isnan(data.t22)) {
    Serial.println("Failed to read from DHT22 Sensor!");
  } else {
    Serial.print("DHT22 Humidity: ");
    Serial.print(data.h22);
    Serial.print("% DHT22 Temperature: ");
    Serial.print(data.t22);
    Serial.println("°C");
  }

  return data;
}