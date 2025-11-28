#ifndef DATA_PAYLOAD_H
#define DATA_PAYLOAD_H

#include <Arduino.h>
#include <ArduinoJson.h>

struct DhtData{
    float h11, t11, h22, t22;
};

String createDataPayload(
    const DhtData& dht,
    float ds_temp,
    int soil_moisture,
    unsigned long timestamp
);

#endif