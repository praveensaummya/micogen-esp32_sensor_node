#include "firebase_api.h"
#include "config.h" // Get all credentials
#include <ArduinoJson.h>

// --- FirebaseManager Implementation ---

FirebaseManager::FirebaseManager() {
    // Set Insecure mode once for the client
    _client.setInsecure();
}

bool FirebaseManager::_authenticate() {
    // ... Authentication logic (copied from the previous iteration, adapted for class members) ...
    Serial.println("\n--- Auth: Starting ---");

    _client.setTimeout(FIREBASE_TIMEOUT_MS);
    
    const char* host = "identitytoolkit.googleapis.com";
    if (!_client.connect(host, 443)) {
        Serial.println("Auth: Connection failed.");
        return false;
    }

    StaticJsonDocument<256> authDoc;
    authDoc["email"] = USER_EMAIL;
    authDoc["password"] = USER_PASS;
    authDoc["returnSecureToken"] = true;
    String authPayload;
    serializeJson(authDoc, authPayload);

    String url = String("/v1/accounts:signInWithPassword?key=") + WEB_API_KEY;

    _client.print(String("POST ") + url + " HTTP/1.1\r\n" +
                  "Host: " + host + "\r\n" +
                  "Content-Type: application/json\r\n" + 
                  "Content-Length: " + authPayload.length() + "\r\n" +
                  "Connection: close\r\n\r\n" +
                  authPayload);

    // Skip Headers
    while (_client.connected() && !_client.find("\r\n\r\n")) { delay(1); }

    // Read Body (max 2048 bytes for token)
    String response;
    while(_client.available()) {
      response += (char)_client.read();
      if (response.length() >= 2048) break; 
    }
    _client.stop();

    int jsonStart = response.indexOf('{');
    if (jsonStart < 0) return false;
    response = response.substring(jsonStart);

    // Parse (Large buffer for large token string)
    StaticJsonDocument<2048> doc;
    DeserializationError error = deserializeJson(doc, response);

    if (!error && doc.containsKey("idToken")) {
        _idToken = doc["idToken"].as<String>();
        _userId = doc["localId"].as<String>();
        _tokenExpires = millis() + (doc["expiresIn"].as<long>() * 1000L);
        Serial.println("Auth: Success. Token valid for 1 hr.");
        return true;
    } else {
        Serial.print("Auth: Failed. ");
        if(doc.containsKey("error")) Serial.println(doc["error"]["message"].as<const char*>());
        return false;
    }
}

bool FirebaseManager::ensureAuthenticated() {
    if (_idToken.length() == 0 || millis() > _tokenExpires) {
        Serial.println("Token expired/missing. Re-authenticating...");
        return _authenticate();
    }
    return true;
}

bool FirebaseManager::sendData(const String& jsonPayload, unsigned long timestamp) {
    if (!ensureAuthenticated()) return false;

    // RTDB Path: /UsersData/<UID>/readings/<TIMESTAMP>.json?auth=<ID_TOKEN>
    String path = "/UsersData/" + _userId + "/readings/" + String(timestamp) + ".json";
    String url = path + "?auth=" + _idToken;

    Serial.printf("RTDB: Sending data to %s\n", path.c_str());

    _client.setTimeout(FIREBASE_TIMEOUT_MS);
    if (!_client.connect(DATABASE_URL_HOST, 443)) {
        Serial.println("RTDB: Connection failed.");
        return false;
    }

    _client.print("PUT " + url + " HTTP/1.1\r\n");
    _client.print("Host: " + String(DATABASE_URL_HOST) + "\r\n");
    _client.print("Content-Type: application/json\r\n");
    _client.print("Content-Length: " + String(jsonPayload.length()) + "\r\n");
    _client.print("Connection: close\r\n\r\n");
    _client.print(jsonPayload);
    
    // Check HTTP status code
    bool success = false;
    while (_client.connected()) {
        String line = _client.readStringUntil('\n');
        if (line.startsWith("HTTP/1.1 200")) {
            success = true;
            Serial.println("RTDB: Upload Success (200 OK)");
        }
        if (line == "\r") break;
    }

    if (!success) {
      Serial.println("RTDB: Upload FAILED. Check server response body/logs.");
    }
    
    _client.stop();
    return success;
}