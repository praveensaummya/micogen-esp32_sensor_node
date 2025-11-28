#ifndef FIREBASE_API_H
#define FIREBASE_API_H

#include <Arduino.h>
#include <WiFiClientSecure.h>

class FirebaseManager{
private:
    String _idToken;
    String _userId;
    unsigned long _tokenExpires;
    WiFiClientSecure _client;//internal client object 

    bool _authenticate(); //Private function for token fetching

public:
    FirebaseManager();

    //Public authentication check/call

    bool ensureAuthenticated();
    bool sendData(const String& jsonPayload, unsigned long timestamp);

};

#endif


