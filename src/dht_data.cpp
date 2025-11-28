#include <DHT.h>
#include <Arduino.h>

// --- EXTERN DECLARATIONS ---
extern DHT dht11;
extern DHT dht22;

// --- DATA STRUCTURES ---
struct DhtData {
  float h11, t11, h22, t22;
};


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

  // DHT22 Reading
  data.h22 = dht22.readHumidity();
  data.t22 = dht22.readTemperature();

  return data;
}