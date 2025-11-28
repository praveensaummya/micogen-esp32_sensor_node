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
    Serial.println(F("Initializing DHT11 on GPIO 4..."));
    dht11.begin();
    
    Serial.println(F("Initializing DHT22 on GPIO 2..."));
    dht22.begin();
    
    // Test read after initialization
    delay(100);
    float test_h = dht22.readHumidity();
    float test_t = dht22.readTemperature();
    
    Serial.print(F("DHT22 test read - T:"));
    Serial.print(test_t);
    Serial.print(F(" H:"));
    Serial.println(test_h);
    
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