# ENS160 + AHT21 Sensor Wiring Guide for ESP32

## Overview
This guide explains how to connect the ENS160 + AHT21 combined sensor module to an ESP32 development board.

## Sensor Pin Description
The ENS160 + AHT21 sensor module has the following pins:
- **VIN** - Main voltage input (3.3V - 5V)
- **3V3** - 3.3V input (alternative to VIN)
- **GND** - Ground connection
- **SCL** - I2C Clock line
- **SDA** - I2C Data line
- **ADD** - I2C Address selection pin
- **CS** - Chip Select (SPI mode, not used in I2C mode)
- **NT** - Interrupt/NotReady pin (optional)

## ESP32 Pin Connections

### Power Connections
| Sensor Pin | ESP32 Pin | Notes |
|------------|-----------|-------|
| VIN | 3.3V | **OR** connect to 5V if you want higher voltage |
| 3V3 | 3.3V | Alternative to VIN (use only one) |
| GND | GND | Common ground |

### I2C Data Connections
| Sensor Pin | ESP32 Pin | Notes |
|------------|-----------|-------|
| SDA | GPIO 21 | I2C Data line |
| SCL | GPIO 22 | I2C Clock line |

### Optional Connections
| Sensor Pin | ESP32 Pin | Notes |
|------------|-----------|-------|
| ADD | GND or 3.3V | I2C address selection (GND = 0x52, 3.3V = 0x53) |
| NT | GPIO (optional) | Interrupt pin for status monitoring |
| CS | Not Connected | Only used in SPI mode (we're using I2C) |

## Complete Wiring Table

### ENS160 + AHT21 Sensor Connections
| ENS160+AHT21 Pin | ESP32 Pin | Wire Color (suggested) |
|------------------|-----------|----------------------|
| VIN | 3.3V | Red |
| GND | GND | Black |
| SDA | GPIO 21 | Blue |
| SCL | GPIO 22 | Yellow |
| ADD | GND | Green |
| 3V3 | Not Connected | - (leave unconnected if using VIN) |
| CS | Not Connected | - (I2C mode only) |
| NT | Not Connected | - (optional, for interrupt) |

### LCD Display Connections (I2C)
| LCD Pin | ESP32 Pin | Notes |
|---------|-----------|-------|
| VCC | 3.3V | LCD power |
| GND | GND | LCD ground |
| SDA | GPIO 21 | **Shares I2C bus with sensor** |
| SCL | GPIO 22 | **Shares I2C bus with sensor** |

## Important: Shared I2C Bus
**Yes, it's perfectly fine to use the same SDA/SCL pins for both LCD and ENS160+AHT21!**

This is exactly how I2C (Inter-Integrated Circuit) communication works:
- Multiple devices share the same SDA (data) and SCL (clock) lines
- Each device has a unique I2C address to identify itself
- The ESP32 microcontroller acts as the master, communicating with each device as needed

### I2C Device Addresses in Your Setup:
- **ENS160+AHT21**: 0x52 (ADD pin connected to GND)
- **LCD Display**: 0x27 (default I2C address)
- **Both devices share GPIO 21 (SDA) and GPIO 22 (SCL)**

## I2C Address Selection
- **ADD pin to GND**: I2C Address = 0x52 (default)
- **ADD pin to 3.3V**: I2C Address = 0x53

Our code uses address **0x52** by default, so connect ADD to GND.

## Code Configuration
The code is configured to use:
- **SDA Pin**: GPIO 21
- **SCL Pin**: GPIO 22
- **I2C Address**: 0x52
- **I2C Speed**: Default 100kHz

## Verification
After wiring:
1. Connect ESP32 to your computer via USB
2. Open Arduino IDE or PlatformIO
3. Upload the code
4. Open Serial Monitor (115200 baud)
5. You should see initialization messages for both AHT20 and ENS160 sensors

## Troubleshooting
- **No sensor detected**: Check power connections and I2C wiring
- **I2C errors**: Verify SDA/SCL connections and ensure no loose wires
- **Sensor initialization fails**: Check that ADD pin is properly connected to GND for address 0x52

## Physical Setup Tips for Multiple I2C Devices

### Bus Wiring
1. **Common Ground**: Connect all GND pins to ESP32 GND
2. **Power Distribution**: Connect all VCC/VIN pins to ESP32 3.3V
3. **I2C Bus**: Connect all SDA pins together to GPIO 21, all SCL pins together to GPIO 22
4. **Pull-up Resistors**: I2C typically needs 4.7kΩ pull-up resistors on SDA and SCL lines (ESP32 has internal pull-ups, but external ones can improve reliability)

### Connection Methods
- **Breadboard**: Easiest for testing - place ESP32 on one side, devices on the other
- **I2C Hub/Splitter**: If devices are spread out physically
- **PCB**: For permanent installations
- **Dupont Wires**: Good for temporary connections

### Bus Length and Reliability
1. Keep total I2C bus length short (less than 1 meter)
2. Avoid running I2C wires parallel to high-current wires
3. For longer runs, consider I2C buffers or dedicated wiring
4. Use twisted pair cables for SDA/SCL if running through conduit

### Address Conflicts
- If you have address conflicts, you can change the ENS160 address by connecting ADD to 3.3V (address becomes 0x53)
- Make sure to update the code if you change addresses
- Most LCD displays allow address changing via solder jumpers (consult your LCD module's datasheet)

## Voltage Considerations
- **3.3V Operation**: Connect VIN to ESP32 3.3V pin (most common setup)
- **5V Operation**: Connect VIN to ESP32 5V pin if sensor supports it
- **Low Power**: Use 3.3V for battery-powered applications