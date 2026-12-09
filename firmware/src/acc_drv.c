#include "acc_drv.h"
#include "mhscpu_i2c.h"
#include "delay.h"

// Experimental dataset
// #define _ACC_X_HIGH (20)
// #define _ACC_X_LOW (-10)
// #define _ACC_Y_HIGH (5)
// #define _ACC_Y_LOW (-5)

#define _ACC_X_HIGH (30)
#define _ACC_X_LOW (-30)
#define _ACC_Y_HIGH (20)
#define _ACC_Y_LOW (-20)

static int16_t _x_offset = 0;
static int16_t _y_offset = 0;

static uint8_t _read_reg(uint8_t reg);
static int16_t _read_axis(uint8_t reg_low);
static void _write_reg(uint8_t reg, uint8_t value);

bool acc_init(void) {
    if (_read_reg(ADXL345_DEVID_REG) != ADXL345_DEVID_VALUE) {
        return false;
    }

    _write_reg(ADXL345_POWER_REG, 0x00);
    delay_ms(10);
    _write_reg(0x31, 0x08);
    delay_ms(10);
    _write_reg(0x2C, 0x07);
    delay_ms(10);

    _write_reg(ADXL345_POWER_REG, 0x08);
    _x_offset = 0;
    _y_offset = 0;
    return true;
}

void acc_calibrate(void) {
    int32_t x_sum = 0;
    int32_t y_sum = 0;
    for (int i = 0; i < 100; i++) {
        x_sum += _read_axis(ADXL345_DATAX0_REG);
        y_sum += _read_axis(ADXL345_DATAY0_REG);
        delay_ms(1);
    }
    // TODO: write to flash
    _x_offset = (int16_t)(x_sum / 100);
    _y_offset = (int16_t)(y_sum / 100);
}

bool acc_is_level(int16_t *x, int16_t *y) {
    if (*x > _ACC_X_LOW && *x < _ACC_X_HIGH && *y > _ACC_Y_LOW && *y < _ACC_Y_HIGH) {
        return true;
    }
    return false;
}

void acc_read_xyz(int16_t *x, int16_t *y, int16_t *z) {

    *x = _read_axis(ADXL345_DATAX0_REG);
    *y = _read_axis(ADXL345_DATAY0_REG);
    *z = _read_axis(ADXL345_DATAZ0_REG);
}

static void _write_reg(uint8_t reg, uint8_t value) {
    uint8_t buf[2] = {reg, value};
    I2C_SetTargetAddress(I2C0, ADXL345_ADDR, I2C_TargetAddressMode_7bit);
    I2C_SendBytes(I2C0, buf, 2, I2C_DataEndCondition_Stop);
}

static uint8_t _read_reg(uint8_t reg) {
    uint8_t data;
    I2C_SetTargetAddress(I2C0, ADXL345_ADDR, I2C_TargetAddressMode_7bit);
    I2C_SendBytes(I2C0, &reg, 1, I2C_DataEndCondition_Restart);
    I2C_ReceiveBytes(I2C0, &data, 1, I2C_DataEndCondition_Stop);
    return data;
}

static int16_t _read_axis(uint8_t reg_low) {
    uint8_t low = _read_reg(reg_low);
    uint8_t high = _read_reg(reg_low + 1);
    return (int16_t)((high << 8) | low);
}
