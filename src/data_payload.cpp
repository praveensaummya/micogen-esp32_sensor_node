#include "data_payload.h"
#include "Arduino.h"
#include "ArduinoJson.h"

//set size slightly generous for  future expansion
#define JSON_DOC_SIZE 256

String createDataPayload(
    const DhtData& dht,
    float ds_temp,
    int soil_moisture,
    unsigned long timestamp
){
    StaticJsonDocument<JSON_DOC_SIZE> doc;

    // Use a nested structure for cleaner Firebase data
    // /readings/<timestamp>/temp/dht22/
    
    // DHT Data (Primary Temp/Hum)
    
    doc["T22"] = dht.t22;
    doc["H22"] = dht.h22;
    doc["T11"] = dht.t11;
    doc["H11"] = dht.h11;
    

    //Substrate Data
    doc["ds18b20"]["temperature"] = ds_temp;
    doc["soil_moisture"] = soil_moisture;
    

    //Metadata
    doc["timestamp"] = timestamp;

    String payload;
    serializeJson(doc, payload);
    return payload;
}