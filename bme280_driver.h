#ifndef BME280_DRIVER_H
#define BME280_DRIVER_H

#include <stdint.h>
#include <stdio.h>
#include "pico/stdlib.h" // Standard library for Pico
#include "hardware/i2c.h" // I2C hardware library. Provides functions to control I2C
#include "pico/binary_info.h" // Binary information library. 

// This is the I2C address of the BME280 sensor. It is either 0x76 or 0x77 depending on the voltage level on the SDO pin.
#define BME280_ADDR 0x76

#define CHIP_ADDR 0xD0

#define BME280_REG_CONFIG 0xF5 // Configuration register
#define BME280_REG_CTRL_MEAS 0xF4 // Control measurement register
#define BME280_REG_RESET 0xE0 // Reset register
#define BME280_REG_CTRL_HUM 0xF2 // Control humidity register

// Configuration of registers for temperature (output data ut[19:0])
#define BME280_REG_TEMP_XLSB 0xFC // Temperature data XLSB - least significant 4 bits (output data ut[3:0])
#define BME280_REG_TEMP_LSB 0xFB // Temperature data LSB - middle byte (output data ut[11:4])
#define BME280_REG_TEMP_MSB 0xFA // Temperature data MSB - most significant byte (output data ut[19:12]) 

// Configuration of registers for pressure (output data up[19:0])
#define BME280_REG_PRESSURE_XLSB 0xF9 // Pressure data XLSB - least significant 4 bits (output data up[3:0])
#define BME280_REG_PRESSURE_LSB 0xF8 // Pressure data LSB - middle byte (output data up[11:4])
#define BME280_REG_PRESSURE_MSB 0xF7 // Pressure data MSB - most significant byte (output data up[19:12])

// Configuration of registers for humidity (output data uh[19:0])
#define BME280_REG_HUMIDITY_LSB 0xFE // Humidity data LSB - least significant byte (output data uh[7:0])
#define BME280_REG_HUMIDITY_MSB 0xFD // Humidity data MSB - most significant byte (output data uh[15:8])

// calibration registers
#define BME280_REG_DIG_T1_LSB 0x88
#define BME280_REG_DIG_T1_MSB 0x89
#define BME280_REG_DIG_T2_LSB 0x8A
#define BME280_REG_DIG_T2_MSB 0x8B
#define BME280_REG_DIG_T3_LSB 0x8C
#define BME280_REG_DIG_T3_MSB 0x8D
#define BME280_REG_DIG_P1_LSB 0x8E
#define BME280_REG_DIG_P1_MSB 0x8F
#define BME280_REG_DIG_P2_LSB 0x90
#define BME280_REG_DIG_P2_MSB 0x91
#define BME280_REG_DIG_P3_LSB 0x92
#define BME280_REG_DIG_P3_MSB 0x93
#define BME280_REG_DIG_P4_LSB 0x94
#define BME280_REG_DIG_P4_MSB 0x95
#define BME280_REG_DIG_P5_LSB 0x96
#define BME280_REG_DIG_P5_MSB 0x97
#define BME280_REG_DIG_P6_LSB 0x98
#define BME280_REG_DIG_P6_MSB 0x99
#define BME280_REG_DIG_P7_LSB 0x9A
#define BME280_REG_DIG_P7_MSB 0x9B
#define BME280_REG_DIG_P8_LSB 0x9C
#define BME280_REG_DIG_P8_MSB 0x9D
#define BME280_REG_DIG_P9_LSB 0x9E
#define BME280_REG_DIG_P9_MSB 0x9F
#define BME280_REG_DIG_H1 0xA1
#define BME280_REG_DIG_H2_LSB 0xE1
#define BME280_REG_DIG_H2_MSB 0xE2
#define BME280_REG_DIG_H3 0xE3
#define BME280_REG_DIG_H4_MSB 0xE4
#define BME280_REG_DIG_H4_LSB 0xE5
#define BME280_REG_DIG_H5_MSB 0xE6
#define BME280_REG_DIG_H5_LSB 0xE5
#define BME280_REG_DIG_H6 0xE7

// number of calibration registers to be read
#define NUM_CALIB_PARAMS 26
#define NUM_CALIB_PARAMS_HUMIDITY 7

// This struct have the calibration parameters for temperature and pressure 
// read from the sensor during initialization
typedef struct bmp280_calib_param {
    // temperature params
    uint16_t dig_t1;
    int16_t dig_t2;
    int16_t dig_t3;

    // pressure params
    uint16_t dig_p1;
    int16_t dig_p2;
    int16_t dig_p3;
    int16_t dig_p4;
    int16_t dig_p5;
    int16_t dig_p6;
    int16_t dig_p7;
    int16_t dig_p8;
    int16_t dig_p9;

    // humidity
    uint8_t  dig_h1;
    int16_t  dig_h2;
    uint8_t  dig_h3;
    int16_t  dig_h4;
    int16_t  dig_h5;
    int8_t   dig_h6;

} bmp280_calib_param;

typedef struct data_bme280 {
    int32_t temperature;
    uint32_t pressure;
    uint32_t humidity;
} data_bme280;

uint8_t read_chip_id();
void bmp280_init(uint8_t sampling_time, uint8_t filter_coefficient, uint8_t osrs_t, uint8_t osrs_p, uint8_t osrs_h, uint8_t mode);
void bmp280_read_raw(int32_t* temp, int32_t* pressure, int32_t* humidity);
void bmp280_reset();
int32_t bmp280_convert_temp(int32_t temp, bmp280_calib_param* params);
uint32_t bmp280_convert_pressure(int32_t pressure, int32_t temp, bmp280_calib_param* params);
uint32_t bmp280_convert_humidity(int32_t humidity, int32_t temp, bmp280_calib_param* params);
void bmp280_get_calib_params(bmp280_calib_param* params);
void bmp280_get_all(int32_t* raw_temperature, int32_t* raw_pressure, int32_t* humidity, data_bme280* data, bmp280_calib_param* params);

#endif // BME280_DRIVER_H