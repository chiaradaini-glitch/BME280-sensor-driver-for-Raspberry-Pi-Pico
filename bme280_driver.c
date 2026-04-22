#include "bme280_driver.h"

uint8_t read_chip_id() {
    uint8_t chip_id;
    uint8_t reg = CHIP_ADDR; // Register address for chip ID
    i2c_write_blocking(i2c_default, BME280_ADDR, &reg, 1, true);  // true to keep master control of bus
    i2c_read_blocking(i2c_default, BME280_ADDR, &chip_id, 1, false);  // false - finished with bus
    return chip_id;
}

void bmp280_init(uint8_t sampling_time, uint8_t filter_coefficient, uint8_t osrs_t, uint8_t osrs_p, uint8_t osrs_h, uint8_t mode) {
    // use the "handheld device dynamic" optimal setting (see datasheet)
    uint8_t buf[2]; // buffer array of 2 bytes for I2C write operations

    // 500ms sampling time, x16 filter
    // So here the 0x04, is the value of 500ms sampling time
    // and the 0x05 is the value for x16 filter coefficient
    // these values come from the datasheet at pag 30. Basically
    // we need to shift them to the correct bit positions in the register
    // because the config register (with adress =xF5) is defined as:
    // [7:5] = Sampling time    (3 bits)
    // [4:2] = Filter coefficient (3 bits)
    // [1:0] = Reserved/unused  (2 bits)
    // So 0x04 = 0000 0100 (binary) and << 5 means shift left 5 positions
    // Result: 1000 0000 (binary) = 0x80
    // Same for 0x05 = 0000 0101 (binary) and << 2 means shift left 2 positions
    // Result: 0001 0100 (binary) = 0x14
    // Now we need to OR these two results to get the final register value
    // 1000 0000  (0x04 << 5)
    // 0001 0100  (0x05 << 2)
    // ---------
    // 1001 0100  (0x94) - Combined result
    // Finally we AND with 0xFC to clear the last two bits (reserved/unused)
    // 1001 0100  (0x94)
    // 1111 1100  (0xFC) - Mask
    // ---------
    // 1001 0100  (0x94) - Final result (unchanged in this case)
    const uint8_t reg_config_val = ((sampling_time << 5) | (filter_coefficient << 2)) & 0xFC;

    // send register number followed by its corresponding value
    buf[0] = BME280_REG_CONFIG; // First byte: register address
    buf[1] = reg_config_val; // Second byte: the value to write
    i2c_write_blocking(i2c_default, BME280_ADDR, buf, 2, false); 

    // osrs_h x1, so we write 0x01 to the ctrl_hum register (with address =0xF2)
    buf[0] = BME280_REG_CTRL_HUM; // First byte: register address
    buf[1] = osrs_h; // Second byte: the value to write
    i2c_write_blocking(i2c_default, BME280_ADDR, buf, 2, false);

    // osrs_t x1, osrs_p x4, normal mode operation
    // ctrl_meas register (with address =0xF4) is defined as:
    // [7:5] = osrs_t (temperature oversampling) (3 bits)
    // [4:2] = osrs_p (pressure oversampling) (3 bits)
    // [1:0] = mode (operation mode) (2 bits)
    // So here we choose osrs_t = 0x01 (x1) (temperature oversampling) and
    // osrs_p = 0x03 (x4) (pressure oversampling) and mode = 0x03 (normal mode)
    // We need to shift them to the correct bit positions in the register
    // and then OR them together to get the final register value
    // 0000 0010  (0x01 << 5)
    // 0000 1100  (0x03 << 2)
    // 0000 0011  (0x03)
    // ---------
    // 0000 1111  (0x0F) - Combined result
    const uint8_t reg_ctrl_meas_val = (osrs_t << 5) | (osrs_p << 2) | (mode);
    buf[0] = BME280_REG_CTRL_MEAS; // First byte: register address
    buf[1] = reg_ctrl_meas_val; // Second byte: the value to write
    i2c_write_blocking(i2c_default, BME280_ADDR, buf, 2, false);
}

void bmp280_read_raw(int32_t* temp, int32_t* pressure, int32_t* humidity) {
    // BMP280 data registers are auto-incrementing and we have 3 temperature and
    // pressure registers each, so we start at 0xF7 and read 6 bytes to 0xFC
    // note: normal mode does not require further ctrl_meas and config register writes

    // BME280 data registers are auto-incrementing and we have 3 temperature,
    // pressure and 2 humidity registers each, so we start at 0xF7 and read 8 bytes to 0xFE

    uint8_t buf[8]; // Create an array to hold the 8 bytes of data
    uint8_t reg = BME280_REG_PRESSURE_MSB; // Start reading from the pressure MSB register
    i2c_write_blocking(i2c_default, BME280_ADDR, &reg, 1, true);  // true to keep master control of bus
    i2c_read_blocking(i2c_default, BME280_ADDR, buf, 8, false);  // false - finished with bus

    // store the 20 bit read in a 32 bit signed integer for conversion
    *pressure = (buf[0] << 12) | (buf[1] << 4) | (buf[2] >> 4);
    *temp = (buf[3] << 12) | (buf[4] << 4) | (buf[5] >> 4);
    // store the 16 bit humidity read in a 16 bit signed integer for conversion
    *humidity = (buf[6] << 8) | buf[7];
}

void bmp280_reset() {
    // reset the device with the power-on-reset procedure
    uint8_t buf[2] = { BME280_REG_RESET, 0xB6 };
    i2c_write_blocking(i2c_default, BME280_ADDR, buf, 2, false);
}

// intermediate function that calculates the fine resolution temperature
// used for both pressure and temperature conversions
int32_t bmp280_convert(int32_t temp, bmp280_calib_param* params) {
    // use the 32-bit fixed point compensation implementation given in the
    // datasheet
    
    int32_t var1, var2;
    var1 = ((((temp >> 3) - ((int32_t)params->dig_t1 << 1))) * ((int32_t)params->dig_t2)) >> 11;
    var2 = (((((temp >> 4) - ((int32_t)params->dig_t1)) * ((temp >> 4) - ((int32_t)params->dig_t1))) >> 12) * ((int32_t)params->dig_t3)) >> 14;
    return var1 + var2;
}

int32_t bmp280_convert_temp(int32_t temp, bmp280_calib_param* params) {
    // uses the BMP280 calibration parameters to compensate the temperature value read from its registers
    int32_t t_fine = bmp280_convert(temp, params);
    return (t_fine * 5 + 128) >> 8;
}

uint32_t bmp280_convert_pressure(int32_t pressure, int32_t temp, bmp280_calib_param* params) {
    // uses the BMP280 calibration parameters to compensate the pressure value read from its registers

    int32_t t_fine = bmp280_convert(temp, params);

    int32_t var1, var2;
    uint32_t converted = 0.0;
    var1 = (((int32_t)t_fine) >> 1) - (int32_t)64000;
    var2 = (((var1 >> 2) * (var1 >> 2)) >> 11) * ((int32_t)params->dig_p6);
    var2 += ((var1 * ((int32_t)params->dig_p5)) << 1);
    var2 = (var2 >> 2) + (((int32_t)params->dig_p4) << 16);
    var1 = (((params->dig_p3 * (((var1 >> 2) * (var1 >> 2)) >> 13)) >> 3) + ((((int32_t)params->dig_p2) * var1) >> 1)) >> 18;
    var1 = ((((32768 + var1)) * ((int32_t)params->dig_p1)) >> 15);
    if (var1 == 0) {
        return 0;  // avoid exception caused by division by zero
    }
    converted = (((uint32_t)(((int32_t)1048576) - pressure) - (var2 >> 12))) * 3125;
    if (converted < 0x80000000) {
        converted = (converted << 1) / ((uint32_t)var1);
    } else {
        converted = (converted / (uint32_t)var1) * 2;
    }
    var1 = (((int32_t)params->dig_p9) * ((int32_t)(((converted >> 3) * (converted >> 3)) >> 13))) >> 12;
    var2 = (((int32_t)(converted >> 2)) * ((int32_t)params->dig_p8)) >> 13;
    converted = (uint32_t)((int32_t)converted + ((var1 + var2 + params->dig_p7) >> 4));
    return converted;
}

uint32_t bmp280_convert_humidity(int32_t humidity, int32_t temp, bmp280_calib_param* params) {

    int32_t t_fine = bmp280_convert(temp, params);
    uint32_t converted = 0;

    int32_t v_x1_u32r;

    v_x1_u32r = (t_fine - ((int32_t)76800));
    v_x1_u32r =
        (((((humidity << 14)
        - (((int32_t)params->dig_h4) << 20)
        - (((int32_t)params->dig_h5) * v_x1_u32r))
        + 16384) >> 15)
        * (((((((v_x1_u32r * ((int32_t)params->dig_h6)) >> 10)
        * (((v_x1_u32r * ((int32_t)params->dig_h3)) >> 11) + 32768)) >> 10)
        + 2097152) * ((int32_t)params->dig_h2) + 8192) >> 14));
    v_x1_u32r = (v_x1_u32r - (((((v_x1_u32r >> 15) * (v_x1_u32r >> 15)) >> 7) * ((int32_t)params->dig_h1)) >> 4));
    v_x1_u32r = (v_x1_u32r < 0 ? 0 : v_x1_u32r);
    v_x1_u32r = (v_x1_u32r > 419430400 ? 419430400 : v_x1_u32r);
    converted = (v_x1_u32r >> 12);

    return converted;
}



void bmp280_get_calib_params(bmp280_calib_param* params) {
    // raw temp and pressure values need to be calibrated according to
    // parameters generated during the manufacturing of the sensor
    // there are 3 temperature params, and 9 pressure params, each with a LSB
    // and MSB register, so we read from 24 registers

    // Read parameters for temperature and pressure
    uint8_t buf[NUM_CALIB_PARAMS] = { 0 };
    uint8_t reg = BME280_REG_DIG_T1_LSB;
    i2c_write_blocking(i2c_default, BME280_ADDR, &reg, 1, true);  // true to keep master control of bus
    // read in one go as register addresses auto-increment
    i2c_read_blocking(i2c_default, BME280_ADDR, buf, NUM_CALIB_PARAMS, false);  // false, we're done reading

    // store these in a struct for later use
    params->dig_t1 = (uint16_t)(buf[1] << 8) | buf[0];
    params->dig_t2 = (int16_t)(buf[3] << 8) | buf[2];
    params->dig_t3 = (int16_t)(buf[5] << 8) | buf[4];

    params->dig_p1 = (uint16_t)(buf[7] << 8) | buf[6];
    params->dig_p2 = (int16_t)(buf[9] << 8) | buf[8];
    params->dig_p3 = (int16_t)(buf[11] << 8) | buf[10];
    params->dig_p4 = (int16_t)(buf[13] << 8) | buf[12];
    params->dig_p5 = (int16_t)(buf[15] << 8) | buf[14];
    params->dig_p6 = (int16_t)(buf[17] << 8) | buf[16];
    params->dig_p7 = (int16_t)(buf[19] << 8) | buf[18];
    params->dig_p8 = (int16_t)(buf[21] << 8) | buf[20];
    params->dig_p9 = (int16_t)(buf[23] << 8) | buf[22];

    params->dig_h1 = buf[25];

    // now read humidity calibration params
    uint8_t buf_h[NUM_CALIB_PARAMS_HUMIDITY] = { 0 };
    uint8_t reg_h = BME280_REG_DIG_H2_LSB;
    i2c_write_blocking(i2c_default, BME280_ADDR, &reg_h, 1, true);
    i2c_read_blocking(i2c_default, BME280_ADDR, buf_h, NUM_CALIB_PARAMS_HUMIDITY, false);

    params->dig_h2 = (int16_t)(buf_h[1] << 8) | buf_h[0];
    params->dig_h3 = buf_h[2];
    params->dig_h4 = (int16_t)((buf_h[3] << 4) | (buf_h[4] & 0x0F));
    params->dig_h5 = (int16_t)((buf_h[5] << 4) | (buf_h[4] >> 4));
    params->dig_h6 = (int8_t)buf_h[6];
}

void bmp280_get_all(int32_t* raw_temperature, int32_t* raw_pressure, int32_t* raw_humidity, data_bme280* data, bmp280_calib_param* params) {
        bmp280_read_raw(raw_temperature, raw_pressure, raw_humidity);

        printf("raw humidity = %d\n", *raw_humidity);

        data->temperature = bmp280_convert_temp(*raw_temperature, params);
        data->pressure = bmp280_convert_pressure(*raw_pressure, *raw_temperature, params);
        data->humidity = bmp280_convert_humidity(*raw_humidity, *raw_temperature, params);

}