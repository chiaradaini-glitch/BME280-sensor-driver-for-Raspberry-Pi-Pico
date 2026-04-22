#include <stdio.h>
#include <stdint.h>
#include "pico/stdlib.h"
#include "hardware/i2c.h"
#include "hardware/gpio.h"
#include "bme280_driver.h"

int main() {
    stdio_init_all();

#if !defined(i2c_default) || !defined(PICO_DEFAULT_I2C_SDA_PIN) || !defined(PICO_DEFAULT_I2C_SCL_PIN)
    #warning i2c / bmp280_i2c example requires a board with I2C pins
        puts("Default I2C pins were not defined");
    return 0;
#else
    printf("Hello, BMP280! Reading temperaure and pressure values from sensor...\n");

    // I2C is "open drain", pull ups to keep signal high when no data is being sent
    // i2c default is i2c0 on the Pico - the 100 * 1000 is 100kHz because it's the standard speed for I2C communications
    // initialize i2c at 100kHz
    int i2c_baudrate = 100 * 1000;
    i2c_init(i2c_default, i2c_baudrate);
    gpio_set_function(PICO_DEFAULT_I2C_SDA_PIN, GPIO_FUNC_I2C);
    gpio_set_function(PICO_DEFAULT_I2C_SCL_PIN, GPIO_FUNC_I2C);
    gpio_pull_up(PICO_DEFAULT_I2C_SCL_PIN);

    // configure BMP280
    // To do this we need some data from the datasheet: sampling time and filter coefficient
    uint8_t sampling_time = 0x04; // 500ms
    uint8_t filter_coefficient = 0x05; // x16
    uint8_t osrs_t = 0x01; // temperature oversampling x1
    uint8_t osrs_p = 0x03; // pressure oversampling x4
    uint8_t osrs_h = 0x01; // humidity oversampling x1
    uint8_t mode = 0x03; // normal mode
    bmp280_init(sampling_time, filter_coefficient, osrs_t, osrs_p, osrs_h, mode);

    // retrieve fixed compensation params
    bmp280_calib_param params;
    bmp280_get_calib_params(&params);

    int32_t raw_temperature;
    int32_t raw_pressure;
    int32_t humidity;
    data_bme280 data;

    sleep_ms(250); // sleep so that data polling and register update don't collide
    while (1) {

        uint8_t chip_id = read_chip_id();
        // printf("Chip ID: 0x%02X\n", chip_id);
        bmp280_get_all(&raw_temperature, &raw_pressure, &humidity, &data, &params);

        // bmp280_read_raw(&raw_temperature, &raw_pressure);
        // int32_t temperature = bmp280_convert_temp(raw_temperature, &params);
        // int32_t pressure = bmp280_convert_pressure(raw_pressure, raw_temperature, &params);
        printf("Pressure = %.3f kPa\n", data.pressure / 1000.f); // .f is floating point - **look the data sheet and understand the 1000
        printf("Temp. = %.2f C\n", data.temperature / 100.f);
        printf("humidity = %.2f %%\n", data.humidity / 1024.f);

        // poll every 500ms
        sleep_ms(500);
    }
#endif
}