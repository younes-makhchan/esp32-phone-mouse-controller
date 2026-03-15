# ESP32 MPU6050 Bluetooth Mouse

This repository contains a PlatformIO project for creating a wireless Bluetooth mouse using an ESP32 microcontroller and an MPU6050 inertial measurement unit (IMU) sensor. The project supports two modes: **Air Mouse** (gyroscope-based for 3D space control) and **Table Mouse** (accelerometer-based for sliding on a surface).

## Purpose

The original code was designed for an air mouse, where gyroscope data controls cursor movement in free space. However, this version has been adapted for a table mouse, utilizing accelerometer data to detect sliding motions on a flat surface, mimicking a traditional optical mouse but using inertial sensing.

Key features:
- Wireless Bluetooth connectivity via BLE (Bluetooth Low Energy)
- Cursor movement using accelerometer (x/y axes for table sliding)
- Scroll wheel control using gyroscope (z-axis rotation)
- Left and right mouse buttons
- ADS (Aim Down Sights) button for precision mode (reduces sensitivity)
- Sub-pixel accumulator for smooth movement
- Configurable sensitivity and deadzones

## Hardware Requirements

- ESP32 development board (e.g., ESP32 DOIT DevKit V1)
- MPU6050 IMU sensor module
- 3 push buttons (for left click, right click, ADS)
- Connecting wires
- Power source (USB for ESP32)

## Pin Connections

Connect the components as follows:

### MPU6050 to ESP32 (I2C)
- MPU6050 VCC → ESP32 3.3V
- MPU6050 GND → ESP32 GND
- MPU6050 SDA → ESP32 GPIO 21
- MPU6050 SCL → ESP32 GPIO 22
- MPU6050 INT → Not used (optional)

### Buttons to ESP32
- Left Button → ESP32 GPIO 25 (with pull-up resistor or use INPUT_PULLUP)
- Right Button → ESP32 GPIO 26 (with pull-up resistor or use INPUT_PULLUP)
- ADS Button → ESP32 GPIO 27 (with pull-up resistor or use INPUT_PULLUP)

**Note:** The buttons are configured with INPUT_PULLUP, so connect one side to GPIO and the other to GND. Pressing the button will pull the pin LOW.

## Software Setup

### Prerequisites
- Install [PlatformIO](https://platformio.org/) (VS Code extension or CLI)
- Ensure you have the ESP32 platform installed in PlatformIO

### Installation and Build
1. Clone or download this repository
2. Open the project folder in VS Code with PlatformIO extension
3. The `platformio.ini` file is already configured for the ESP32 DOIT DevKit V1 board
4. Build the project:
   ```
   platformio run --environment esp32doit-devkit-v1
   ```
5. Upload to ESP32:
   ```
   platformio run --target upload --environment esp32doit-devkit-v1
   ```

### Dependencies
The project uses the following libraries (automatically installed via PlatformIO):
- `adafruit/Adafruit MPU6050@^2.2.6` - For MPU6050 sensor communication
- `t-vk/ESP32 BLE Mouse@0.3.1` - For Bluetooth mouse functionality

### Configuration
Tuning parameters are defined at the top of `src/main.cpp`:
- `BASE_SENSITIVITY`: Base movement speed
- `MAX_SENSITIVITY`: Maximum speed cap
- `CURVE_EXPONENT`: Sensitivity curve (1.0 = linear, higher = more aggressive)
- `ACCEL_DEADZONE`: Deadzone for accelerometer noise
- `GYRO_DEADZONE`: Deadzone for gyroscope (used for scroll)
- `SCROLL_SENSITIVITY`: Scroll wheel sensitivity

Adjust these values based on your setup and preferences.

## Usage

1. Power on the ESP32
2. The device will calibrate sensors during startup (keep it still)
3. Pair the ESP32 as a Bluetooth mouse with your computer/phone
4. Place on a flat surface for table mouse mode:
   - Slide left/right/up/down to move cursor
   - Twist the device to scroll
   - Press GPIO 25 for left click, GPIO 26 for right click
   - Hold GPIO 27 for precision mode (reduced sensitivity)

## Troubleshooting

- **No movement**: Check I2C connections and sensor calibration
- **Erratic movement**: Increase deadzone values or recalibrate
- **Bluetooth not connecting**: Ensure BLE is enabled on your device
- **Build errors**: Verify PlatformIO installation and ESP32 platform

## Switching Between Modes

The current code is set for table mouse (accelerometer-based). To switch back to air mouse:
- Change accelerometer data to gyroscope data in the movement calculation
- Adjust sensitivities accordingly

## Contributing

Feel free to modify and improve the code. Pull requests are welcome!

## License

This project is open-source. Use at your own risk.