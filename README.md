# ESP32 Mushroom Farm - Private Project

A complete ESP32-based environmental monitoring system for mushroom farming with Firebase integration. This is a private project with secure credential management.


### Using config.h

1. **Template available:**
   - `include/config_template.h` - Reference template
   - `include/config.h` - Your actual configuration file

2. **Add your credentials:**
   - Open `include/config.h` in your editor
   - Replace all placeholder values with your actual credentials
   - Credentials are protected in `.gitignore` from accidental commits

### Alternative: Environment Variables

For enhanced security, use environment variables:

1. **Create secrets.h file:**
   ```cpp
   #ifndef SECRETS_H
   #define SECRETS_H
   
   #define WIFI_SSID getenv("MUSHROOM_WIFI_SSID")
   #define WIFI_PASSWORD getenv("MUSHROOM_WIFI_PASSWORD")
   // Add other credentials...
   
   #endif
   ```

2. **Set environment variables:**
   ```bash
   export MUSHROOM_WIFI_SSID="YourWiFiName"
   export MUSHROOM_WIFI_PASSWORD="YourWiFiPassword"
   # Set other variables...
   ```

## 📋 Required Credentials

### WiFi Configuration
- `WIFI_SSID`: Your WiFi network name
- `WIFI_PASSWORD`: Your WiFi password

### Firebase Configuration
- `WEB_API_KEY`: Firebase Web API Key
- `DATABASE_URL_HOST`: Your Firebase Realtime Database URL
- `USER_EMAIL`: Firebase user email
- `USER_PASS`: Firebase user password

## 🛠️ Hardware Setup

### Pin Connections
| Component | ESP32 Pin | Notes |
|-----------|-----------|--------|
| DHT22     | GPIO 4    | Backup Temperature/Humidity |
| DS18B20   | GPIO 32   | OneWire Bus |
| Soil Moisture | GPIO 33 | ADC1_CH5 (raw ADC) |
| LCD SDA   | GPIO 21   | I2C Data |
| LCD SCL   | GPIO 22   | I2C Clock |

### Required Libraries
- DHT sensor library
- OneWire library
- DallasTemperature library
- LiquidCrystal_I2C library
- ArduinoJson library

## 🚀 Installation & Setup

1. **Clone the repository:**
   ```bash
   git clone <repository-url>
   cd mr_farm_ccp
   ```

2. **Install PlatformIO** (if not already installed):
   ```bash
   pip install platformio
   ```

3. **Setup credentials securely:**
   - Copy `include/config_template.h` to `include/config.h`
   - Fill in your actual credentials
   - Ensure `include/config.h` is in your `.gitignore`

4. **Build and upload:**
   ```bash
   pio run --target upload
   ```

## 📊 Project Structure

```
├── src/
│   ├── main.cpp              # Main application logic
│   ├── communication/        # mqtt_client_pico.cpp (PicoMQTT), debug.cpp (serial UI)
│   └── sensors/              # dht_data.cpp, ds18b20_sensor.cpp, ldr_sensor.cpp,
│                             # soil_moisture.cpp, globals.cpp
├── include/
│   ├── config.h              # Configuration (not committed)
│   ├── config_template.h     # Template for setup
│   ├── secrets.h             # Credentials (not committed)
│   ├── secrets_template.h    # Credentials template
│   ├── mqtt_config.h         # MQTT topics & settings
│   └── sensor_data.h         # Data structure definitions
└── .gitignore                # Prevents committing sensitive files
```

## 🔧 Configuration

### Soil Moisture Sensor (v2)
The Soil Moisture v2 sensor is read as a **raw ADC value** (0–4095 on the ESP32 12-bit ADC) — no calibration values are needed in `config.h`. Lower raw value = drier soil, higher raw value = wetter soil (0 = dry soil, 1023 = saturated soil on the 10-bit scale).

Interpretation (printed automatically in the serial output via `interpretSoilMoisture()`):
- **0–200**: Dry soil; time to water
- **200–400**: Soil is moderately moist
- **400–600**: Soil is moist; no need to water
- **600–800**: Soil is quite wet
- **800–1023**: Soil is saturated; no more watering required

### LCD Settings
- Default: 16x2 I2C display at address 0x27
- Modify `LCD_ADDRESS`, `LCD_COLS`, `LCD_ROW` for different displays

### Timing Settings
- `SEND_INTERVAL`: Time between PicoMQTT sensor-data updates (default: 20 seconds)

## 📱 Firebase Setup

1. Create a Firebase project at https://console.firebase.google.com
2. Enable Authentication with Email/Password
3. Create a Realtime Database
4. Get your Web API Key from Project Settings
5. Update the credentials in your config.h

## 🔍 Monitoring

The system provides:
- Real-time LCD display of sensor readings
- Serial monitor output for debugging
- Automatic Firebase data uploads
- WiFi reconnection handling

### Serial Commands
Access the serial monitor (115200 baud) to use manual commands:

| Command | Description |
|---------|-------------|
| `wifi` | Run WiFi diagnostic and scan for networks |
| `reset` | Manually reset WiFi connection |
| `status` | Show current WiFi connection status |
| `help` | Display available commands |

**Note**: Periodic WiFi testing has been removed for improved efficiency. WiFi status is now only checked when needed (before data transmission).

## 🐛 Troubleshooting

### Common Issues
1. **WiFi Connection Failed**: Verify SSID and password in config.h
2. **Firebase Authentication Failed**: Check API key and user credentials
3. **Sensor Reading Errors**: Verify pin connections and sensor functionality
4. **LCD Not Displaying**: Check I2C connections and address

### Debug Mode
Enable detailed logging by modifying the Serial print statements in the code.

## ⚠️ Security Notes

- Never commit actual credentials to version control
- Use different credentials for development and production
- Regularly rotate your Firebase user passwords
- Consider using environment variables for credential management
- Monitor your Firebase usage and set up billing alerts

## 🔐 Security Best Practices

For your private project:
1. Regularly rotate your Firebase passwords
2. Monitor your Firebase usage and set up billing alerts
3. Keep your WiFi network secure
4. Consider using environment variables for enhanced security
5. Backup your configuration safely

## 🛠️ Maintenance

- Monitor sensor calibration values periodically
- Check Firebase connection logs for issues
- Update libraries when security patches are available
- Test WiFi reconnection functionality regularly