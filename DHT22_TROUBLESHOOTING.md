# DHT22 Troubleshooting Guide

## 🔍 DHT22 Issues - "NO DATA" Diagnosis

Your DHT22 is returning `nan` values, which means **no communication** with the sensor.

## ✅ Code Configuration (CONFIRMED CORRECT)
- **GPIO Pin**: 2 (correct)
- **Sensor Type**: DHT22 (correct)
- **Initialization**: Proper begin() calls

## 🔧 Hardware Issues to Check

### 1. **Wiring Connections** 🔌
```
DHT22 Pin Layout:
1 (VDD)  → 3.3V
2 (DATA) → GPIO 2
3 (NC)   → Not Connected
4 (GND)  → GND
```

**Check:**
- ✅ **Pin 1**: Connected to 3.3V (not 5V!)
- ✅ **Pin 2**: Connected to ESP32 GPIO 2
- ✅ **Pin 4**: Connected to GND

### 2. **Pull-up Resistor** ⚡
**REQUIRED**: DHT sensors need a 10kΩ pull-up resistor between VDD (3.3V) and DATA pin (GPIO 2)

```
3.3V ---- 10kΩ ---- GPIO 2 ---- DHT22 Pin 2
                |
               DHT22 Pin 1 (VDD)
```

### 3. **Power Supply** 🔋
- **Voltage**: DHT22 needs 3.3V (not 5V)
- **Current**: Ensure ESP32 can supply enough current
- **Stability**: Power fluctuations can cause communication failures

### 4. **Sensor Quality** 🛠️
- Test with a known-good DHT22
- Some cheap clones have poor quality control

## 🔄 Testing Steps

### Step 1: Basic Connection Test
1. **Disconnect DHT22**
2. **Measure voltage** on DHT22 VDD pin → Should be 3.3V
3. **Check continuity** between ESP32 GPIO 2 and DHT22 DATA pin

### Step 2: With DHT22 Connected
1. **Add pull-up resistor** (10kΩ between 3.3V and GPIO 2)
2. **Check Serial monitor** during startup for DHT22 test read
3. **Look for test values** during initialization

### Step 3: Alternative Testing
1. **Swap DHT11 and DHT22** to test if GPIO pins work
2. **Use single sensor** to isolate issues
3. **Test with Arduino** (different platform) to rule out ESP32 issues

## 🚨 Quick Fixes to Try

1. **Add 10kΩ pull-up resistor**
2. **Verify 3.3V power supply** (not 5V!)
3. **Check pin connections** (especially GPIO 2)
4. **Try different DHT22 sensor** if available

## 📊 Expected Serial Output

**With working DHT22:**
```
Initializing DHT22 on GPIO 2...
DHT22 test read - T:25.3 H:45.2
```

**Current (broken) DHT22:**
```
Initializing DHT22 on GPIO 2...
DHT22 test read - T:nan H:nan
```

The **pull-up resistor** is the most common issue - DHT sensors cannot communicate reliably without it!