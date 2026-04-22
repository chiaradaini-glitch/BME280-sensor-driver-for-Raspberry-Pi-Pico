# BME280 Sensor Driver for Raspberry Pi Pico

A C-based driver for the BME280 environmental sensor running on the Raspberry Pi Pico microcontroller.

## Overview

This project implements a complete driver for the **BME280** (Bosch Sensortec) sensor, which measures:
- **Temperature** (with oversampling control)
- **Pressure** (with oversampling control)
- **Humidity** (with oversampling control)

The sensor communicates with the Pico via **I2C protocol** at 100kHz standard speed.

## Hardware Requirements

- Raspberry Pi Pico W (or Pico 2 W)
- BME280 sensor module
- I2C connection:
  - **SDA Pin**: GPIO 20
  - **SCL Pin**: GPIO 21
  - Pull-up resistors (4.7kΩ recommended)

## Project Structure

```
BME280/
├── BME280.c              # Main application file
├── bme280_driver.c       # BME280 driver implementation
├── bme280_driver.h       # BME280 driver header and register definitions
├── CMakeLists.txt        # CMake build configuration
├── pico_sdk_import.cmake # Pico SDK import helper
└── README.md             # This file
```

## Features

- **I2C Communication**: Uses Pico's hardware I2C interface
- **Sensor Configuration**: Customizable sampling rates and oversampling
- **Compensation Parameters**: Reads and applies factory calibration data
- **Multiple Sensors**: Supports BME280 I2C addresses 0x76 and 0x77
- **USB Output**: Data printed via USB serial (115200 baud default)

## Configuration

The sensor is configured with the following parameters in `BME280.c`:

```c
uint8_t sampling_time = 0x04;      // 500ms
uint8_t filter_coefficient = 0x05; // x16
uint8_t osrs_t = 0x01;             // Temperature oversampling x1
uint8_t osrs_p = 0x03;             // Pressure oversampling x4
uint8_t osrs_h = 0x01;             // Humidity oversampling x1
uint8_t mode = 0x03;               // Normal mode
```

Adjust these values based on your accuracy and power consumption requirements.

## Building

### Prerequisites
- Raspberry Pi Pico SDK 2.2.0
- CMake 3.13+
- ARM GCC toolchain
- Ninja build system

### Build Steps

```bash
cd /Users/cdaini/BME280
cmake -B build
cmake --build build
```

Or use the VS Code task: **Compile Project**

## Flashing

### Via picotool
```bash
picotool load build/BME280.uf2 -fx
```

Or use the VS Code task: **Run Project**

### Via CMSIS-DAP Debugger
Use the VS Code task: **Flash** for CMSIS-DAP debugging interface.

## Usage

Once programmed, the Pico will:
1. Initialize I2C at 100kHz on pins 20/21
2. Configure the BME280 sensor
3. Continuously read temperature, pressure, and humidity
4. Output values via USB serial connection

Connect via serial monitor at 115200 baud to view readings.

## Register Map

The driver implements the following register groups:

- **Configuration**: Control measurement, filters, and humidity settings
- **Data Registers**: Raw ADC values for temperature, pressure, and humidity
- **Calibration Registers**: Factory trim coefficients (automatically read)
- **Chip ID**: 0xD0 register for sensor identification

## Key Functions

- `bmp280_init()` - Initialize sensor with configuration parameters
- `bmp280_get_calib_params()` - Read calibration compensation parameters
- `read_chip_id()` - Read and verify sensor chip ID
- `bme280_read_raw()` - Read raw sensor data and compensate

## Development Notes

- The default I2C address is **0x76**. Modify `BME280_ADDR` in `bme280_driver.h` if your sensor uses 0x77
- Sampling time of 500ms is recommended to avoid collisions between data polling and register updates
- All sensor readings are compensated using factory calibration data

## References

- [BME280 Datasheet](https://www.bosch-sensortec.com/products/environmental-sensors/humidity-sensors-bme280/)
- [Raspberry Pi Pico Documentation](https://www.raspberrypi.com/documentation/microcontrollers/raspberry-pi-pico.html)
- [Pico SDK I2C Examples](https://github.com/raspberrypi/pico-sdk/tree/master/examples/i2c)

## License

Project specific code: MIT License

## Author

Created for embedded systems environmental monitoring applications.
