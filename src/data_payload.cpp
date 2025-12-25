#include "data_payload.h"
#include "Arduino.h"
#include "ArduinoJson.h"

//set size slightly generous for future expansion
#define JSON_DOC_SIZE 512

String createDataPayload(
    const DhtData& dht,
    float ds_temp,
    int soil_moisture,
    unsigned long timestamp
){
    JsonDocument doc;

    // Primary sensor data (AHT21 temperature and humidity) - REQUIRED by Cloud Run function
    doc["temperature"] = dht.aht_temp;
    doc["humidity"] = dht.aht_humidity;
    
    // ENS160 air quality data - OPTIONAL fields expected by Cloud Run function
    if (dht.ens_eco2 > 0) {
        doc["co2"] = dht.ens_eco2;  // Map eCO2 to co2 field
    }
    
    if (dht.ens_aqi > 0) {
        doc["airQuality"] = dht.ens_aqi;
    }
    
    // Soil moisture - OPTIONAL field expected by Cloud Run function
    doc["soilMoisture"] = soil_moisture;
    
    // Optional: Add other sensor data for reference (not required by Cloud Run)
    // DHT22 data for comparison
    if (!isnan(dht.dht22_temp)) {
        doc["dht22_temperature"] = dht.dht22_temp;
    }
    
    if (!isnan(dht.dht22_humidity)) {
        doc["dht22_humidity"] = dht.dht22_humidity;
    }
    
    // DS18B20 temperature
    if (!isnan(ds_temp)) {
        doc["ds18b20_temperature"] = ds_temp;
    }
    
    // ENS160 detailed data (for debugging, not required)
    if (dht.ens_tvoc > 0) {
        doc["tvoc"] = dht.ens_tvoc;
    }
    
    // LDR light sensor data
    doc["lightIntensity"] = dht.ldr_light_percentage;
    doc["ldrRawValue"] = dht.ldr_raw_value;
    doc["ldrDigitalValue"] = dht.ldr_digital_value;

    String payload;
    serializeJson(doc, payload);
    return payload;
}