#include "../include/espnow_handler.h"
#include "sd_card.h"
#include "../include/wifi_config.h"
#include <Arduino_JSON.h>

// Global variables for callback communication (must be static for ESP-NOW)
sensor_data_t* ESPNowHandler::g_receivedData = nullptr;
bool* ESPNowHandler::g_dataReceived = nullptr;
unsigned long* ESPNowHandler::g_lastDataTime = nullptr;

ESPNowHandler::ESPNowHandler() : macAddress(""), isInitialized(false), server(nullptr), events(nullptr) {
}

void ESPNowHandler::onDataReceived(const uint8_t* mac, const uint8_t* incomingData, int len) {
    // Copies the sender mac address to a string
    char macStr[18];
    Serial.print("Packet received from: ");
    snprintf(macStr, sizeof(macStr), "%02x:%02x:%02x:%02x:%02x:%02x",
             mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);
    Serial.println(macStr);
    
    if (g_receivedData && g_dataReceived && g_lastDataTime) {
        if (len == sizeof(sensor_data_t)) {
            memcpy(g_receivedData, incomingData, sizeof(sensor_data_t));
            *g_dataReceived = true;
            *g_lastDataTime = millis();
            
            // Save data to SD card immediately
            saveDataToSD(*g_receivedData);
            
            // Create JSON formatted data for web interface
            String jsonString = formatSensorDataToJSON(*g_receivedData);
            
            Serial.printf("Board ID: %u bytes\n", len);
            Serial.printf("AHT21 Temperature: %4.2f °C\n", g_receivedData->aht21_temperature);
            Serial.printf("AHT21 Humidity: %4.2f %%\n", g_receivedData->aht21_humidity);
            Serial.printf("DHT22 Temperature: %4.2f °C\n", g_receivedData->dht22_temperature);
            Serial.printf("DHT22 Humidity: %4.2f %%\n", g_receivedData->dht22_humidity);
            Serial.printf("Soil Moisture: %4.2f %%\n", g_receivedData->soil_moisture);
            Serial.printf("DS18B20 Temperature: %4.2f °C\n", g_receivedData->ds18b20_temp);
            Serial.printf("ENS TVOC: %u\n", g_receivedData->ens_tvoc);
            Serial.printf("ENS eCO2: %u\n", g_receivedData->ens_eco2);
            Serial.printf("ENS AQI: %u\n", g_receivedData->ens_aqi);
            Serial.printf("LDR Light: %4.2f %%\n", g_receivedData->ldr_light_percentage);
            Serial.printf("Status: %s\n", g_receivedData->status);
            Serial.println();
            
            // Send to web clients (this will be handled by the class instance)
            // Note: This is a limitation of static callbacks, we'll handle this differently
        } else {
            Serial.printf("Data length error: %d bytes\n", len);
        }
    }
}

String ESPNowHandler::formatSensorDataToJSON(const sensor_data_t& data) {
    JSONVar board;
    
    board["timestamp"] = (unsigned long)data.timestamp;
    
    // AHT21 sensor data
    board["aht21_temperature"] = data.aht21_temperature;
    board["aht21_humidity"] = data.aht21_humidity;
    board["aht21_valid"] = data.aht21_valid;
    
    // DHT22 sensor data
    board["dht22_temperature"] = data.dht22_temperature;
    board["dht22_humidity"] = data.dht22_humidity;
    board["dht22_valid"] = data.dht22_valid;
    
    // Other sensors
    board["soil_moisture"] = data.soil_moisture;
    board["ds18b20_temp"] = data.ds18b20_temp;
    board["ens_tvoc"] = (unsigned int)data.ens_tvoc;
    board["ens_eco2"] = (unsigned int)data.ens_eco2;
    board["ens_aqi"] = (unsigned int)data.ens_aqi;
    board["ldr_light_percentage"] = data.ldr_light_percentage;
    board["ldr_raw_value"] = data.ldr_raw_value;
    board["ldr_digital_value"] = data.ldr_digital_value;
    board["status"] = String(data.status);
    
    String jsonString = JSON.stringify(board);
    return jsonString;
}

bool ESPNowHandler::initialize() {
    // Set the device as a Station and Soft Access Point simultaneously (like in sample)
    WiFi.mode(WIFI_AP_STA);
    
    // Set up Access Point with a known SSID for sender to sync with
    WiFi.softAP("ESP32_RECEIVER", "password123");
    delay(100);
    Serial.print("Access Point IP: ");
    Serial.println(WiFi.softAPIP());
    
    // Set device as a Wi-Fi Station
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
    int attempts = 0;
    while (WiFi.status() != WL_CONNECTED && attempts < 20) {
        delay(1000);
        Serial.println("Setting as a Wi-Fi Station..");
        attempts++;
    }
    
    if (WiFi.status() == WL_CONNECTED) {
        Serial.print("Station IP Address: ");
        Serial.println(WiFi.localIP());
        Serial.print("Wi-Fi Channel: ");
        Serial.println(WiFi.channel());
    } else {
        Serial.println("Failed to connect to WiFi, continuing with AP mode only");
    }
    
    // Init ESP-NOW
    esp_err_t initResult = esp_now_init();
    if (initResult != ESP_OK) {
        Serial.println("Error initializing ESP-NOW");
        isInitialized = false;
        return false;
    }
    
    // Once ESPNow is successfully Init, we will register for recv CB to
    // get recv packer info
    esp_err_t cbResult = esp_now_register_recv_cb(ESPNowHandler::onDataReceived);
    if (cbResult != ESP_OK) {
        Serial.println("Error registering ESP-NOW receive callback");
        isInitialized = false;
        return false;
    }
    
    // Get MAC address of this device
    macAddress = WiFi.macAddress();
    
    // Print channel info for sender reference
    Serial.printf("ESP-NOW Receiver ready on channel %d\n", WiFi.channel());
    Serial.println("Sender should scan for SSID: ESP32_RECEIVER");
    
    isInitialized = true;
    return true;
}

bool ESPNowHandler::initializeWebServer() {
    // Create web server
    server = new AsyncWebServer(80);
    events = new AsyncEventSource("/events");
    
    // Serve the main page
    server->on("/", HTTP_GET, [](AsyncWebServerRequest *request){
        request->send(200, "text/html", getIndexHTML());
    });
    
    // Handle events
    events->onConnect([](AsyncEventSourceClient *client){
        if(client->lastId()){
            Serial.printf("Client reconnected! Last message ID that it got is: %u\n", client->lastId());
        }
        // send event with message "hello!", id current millis
        // and set reconnect delay to 1 second
        client->send("hello!", NULL, millis(), 10000);
    });
    
    server->addHandler(events);
    server->begin();
    
    Serial.println("Web server started");
    return true;
}

bool ESPNowHandler::isReady() const {
    return isInitialized;
}

String ESPNowHandler::getMacAddress() const {
    return macAddress;
}

size_t ESPNowHandler::getExpectedDataSize() const {
    return sizeof(sensor_data_t);
}

bool ESPNowHandler::verifyInterface() {
    if (!isInitialized) {
        return false;
    }
    
    // Check WiFi mode (should be AP_STA)
    if (WiFi.getMode() != WIFI_AP_STA) {
        return false;
    }
    
    // Try to get peer count to verify interface
    esp_now_peer_num_t peerNum;
    esp_err_t result = esp_now_get_peer_num(&peerNum);
    if (result != ESP_OK) {
        return false;
    }
    
    return true;
}

String ESPNowHandler::getStatusString() const {
    String status = "ESP-NOW: " + String(isInitialized ? "OK" : "Error");
    
    if (isInitialized) {
        esp_now_peer_num_t peerNum;
        esp_err_t result = esp_now_get_peer_num(&peerNum);
        if (result == ESP_OK) {
            status += ", Peers: " + String(peerNum.total_num);
        }
        status += ", WiFi: " + String(WiFi.status() == WL_CONNECTED ? "Connected" : "Disconnected");
        status += ", IP: " + WiFi.localIP().toString();
    }
    
    return status;
}

void ESPNowHandler::setCallbackData(sensor_data_t* data, bool* received, unsigned long* lastTime) {
    g_receivedData = data;
    g_dataReceived = received;
    g_lastDataTime = lastTime;
}

bool ESPNowHandler::addPeer(const uint8_t* peerMac) {
    if (!isInitialized) {
        return false;
    }
    
    // Add a small delay to ensure ESP-NOW is fully ready
    delay(100);
    
    // Check if peer already exists
    esp_now_peer_info_t peerInfo;
    memcpy(peerInfo.peer_addr, peerMac, 6);
    peerInfo.channel = 0;  // Use current channel
    peerInfo.encrypt = false;  // No encryption for sensor data
    
    if (esp_now_is_peer_exist(peerMac)) {
        if (esp_now_del_peer(peerMac) != ESP_OK) {
            return false;
        }
        delay(50);  // Small delay after removal
    }
    
    // Add the peer with retry logic
    esp_err_t result = esp_now_add_peer(&peerInfo);
    if (result != ESP_OK) {
        return false;
    }
    
    return true;
}

bool ESPNowHandler::removePeer(const uint8_t* peerMac) {
    if (!isInitialized) {
        return false;
    }
    
    if (esp_now_del_peer(peerMac) != ESP_OK) {
        return false;
    }
    
    return true;
}

bool ESPNowHandler::addSenderPeer() {
    // Get the configured sender MAC address
    const uint8_t* senderMac = getSenderMacAddress();
    return addPeer(senderMac);
}

void ESPNowHandler::listPeers() {
    if (!isInitialized) {
        return;
    }
    
    // Get the number of peers
    esp_now_peer_num_t peerNum;
    if (esp_now_get_peer_num(&peerNum) != ESP_OK) {
        return;
    }
    
    Serial.printf("Peers: %d\n", peerNum.total_num);
}

void ESPNowHandler::sendDataToWebClients(const String& jsonString, const String& eventType) {
    if (events && isInitialized) {
        events->send(jsonString.c_str(), eventType.c_str(), millis());
    }
}

// HTML template for the web interface
const char* ESPNowHandler::getIndexHTML() {
    return R"rawliteral(
<!DOCTYPE HTML><html>
<head>
  <title>ESP32 Farm Monitoring System</title>
  <meta name="viewport" content="width=device-width, initial-scale=1">
  <link rel="stylesheet" href="https://use.fontawesome.com/releases/v5.7.2/css/all.css" integrity="sha384-fnmOCqbTlWIlj8LyTjo7mOUStjsKC4pOpQbqyi7RrhN7udi9RwhKkMHpvLbHG9Sr" crossorigin="anonymous">
  <link rel="icon" href="data:,">
  <style>
    html {font-family: Arial; display: inline-block; text-align: center;}
    p {  font-size: 1.2rem;}
    body {  margin: 0;}
    .topnav { overflow: hidden; background-color: #2f4468; color: white; font-size: 1.7rem; }
    .content { padding: 20px; }
    .card { background-color: white; box-shadow: 2px 2px 12px 1px rgba(140,140,140,.5); }
    .cards { max-width: 1200px; margin: 0 auto; display: grid; grid-gap: 2rem; grid-template-columns: repeat(auto-fit, minmax(300px, 1fr)); }
    .reading { font-size: 2.8rem; }
    .packet { color: #bebebe; }
    .card.temperature { color: #fd7e14; }
    .card.humidity { color: #1b78e2; }
    .card.soil { color: #8b4513; }
    .card.air { color: #6f42c1; }
    .card.light { color: #ffc107; }
  </style>
</head>
<body>
  <div class="topnav">
    <h3>ESP32 Farm Monitoring System</h3>
  </div>
  <div class="content">
    <div class="cards">
      <div class="card temperature">
        <h4><i class="fas fa-thermometer-half"></i> AHT21 TEMPERATURE</h4><p><span class="reading"><span id="aht21_temp"></span> &deg;C</span></p>
      </div>
      <div class="card humidity">
        <h4><i class="fas fa-tint"></i> AHT21 HUMIDITY</h4><p><span class="reading"><span id="aht21_hum"></span> &percnt;</span></p>
      </div>
      <div class="card temperature">
        <h4><i class="fas fa-thermometer-half"></i> DHT22 TEMPERATURE</h4><p><span class="reading"><span id="dht22_temp"></span> &deg;C</span></p>
      </div>
      <div class="card humidity">
        <h4><i class="fas fa-tint"></i> DHT22 HUMIDITY</h4><p><span class="reading"><span id="dht22_hum"></span> &percnt;</span></p>
      </div>
      <div class="card soil">
        <h4><i class="fas fa-seedling"></i> SOIL MOISTURE</h4><p><span class="reading"><span id="soil"></span> &percnt;</span></p>
      </div>
      <div class="card temperature">
        <h4><i class="fas fa-thermometer-half"></i> DS18B20 TEMPERATURE</h4><p><span class="reading"><span id="ds18b20_temp"></span> &deg;C</span></p>
      </div>
      <div class="card air">
        <h4><i class="fas fa-wind"></i> ENS TVOC</h4><p><span class="reading"><span id="tvoc"></span> ppb</span></p>
      </div>
      <div class="card air">
        <h4><i class="fas fa-cloud"></i> ENS eCO2</h4><p><span class="reading"><span id="eco2"></span> ppm</span></p>
      </div>
      <div class="card air">
        <h4><i class="fas fa-smog"></i> ENS AQI</h4><p><span class="reading"><span id="aqi"></span></span></p>
      </div>
      <div class="card light">
        <h4><i class="fas fa-sun"></i> LDR LIGHT INTENSITY</h4><p><span class="reading"><span id="ldr_light"></span> &percnt;</span></p>
      </div>
      <div class="card light">
        <h4><i class="fas fa-signal"></i> LDR RAW VALUE</h4><p><span class="reading"><span id="ldr_raw"></span></span></p>
      </div>
      <div class="card light">
        <h4><i class="fas fa-toggle-on"></i> LDR DIGITAL</h4><p><span class="reading"><span id="ldr_digital"></span></span></p>
      </div>
    </div>
  </div>
<script>
if (!!window.EventSource) {
 var source = new EventSource('/events');
 
 source.addEventListener('open', function(e) {
  console.log("Events Connected");
 }, false);
 source.addEventListener('error', function(e) {
  if (e.target.readyState != EventSource.OPEN) {
    console.log("Events Disconnected");
  }
 }, false);
 
 source.addEventListener('message', function(e) {
  console.log("message", e.data);
 }, false);
 
 source.addEventListener('new_readings', function(e) {
  console.log("new_readings", e.data);
  var obj = JSON.parse(e.data);
  
  // Update AHT21 values
  document.getElementById("aht21_temp").innerHTML = obj.aht21_temperature.toFixed(2);
  document.getElementById("aht21_hum").innerHTML = obj.aht21_humidity.toFixed(2);
  
  // Update DHT22 values
  document.getElementById("dht22_temp").innerHTML = obj.dht22_temperature.toFixed(2);
  document.getElementById("dht22_hum").innerHTML = obj.dht22_humidity.toFixed(2);
  
  // Update soil moisture
  document.getElementById("soil").innerHTML = obj.soil_moisture.toFixed(2);
  
  // Update DS18B20
  document.getElementById("ds18b20_temp").innerHTML = obj.ds18b20_temp.toFixed(2);
  
  // Update ENS values
  document.getElementById("tvoc").innerHTML = obj.ens_tvoc;
  document.getElementById("eco2").innerHTML = obj.ens_eco2;
  document.getElementById("aqi").innerHTML = obj.ens_aqi;
  
  // Update LDR values
  document.getElementById("ldr_light").innerHTML = obj.ldr_light_percentage.toFixed(2);
  document.getElementById("ldr_raw").innerHTML = obj.ldr_raw_value;
  document.getElementById("ldr_digital").innerHTML = obj.ldr_digital_value;
 }, false);
}
</script>
</body>
</html>)rawliteral";
}