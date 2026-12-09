#ifndef __ACC_DRV_H__
#define __ACC_DRV_H__

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include <stdbool.h>

#define ADXL345_ADDR        0x53
#define ADXL345_DEVID_REG   0x00
#define ADXL345_DATAX0_REG  0x32
#define ADXL345_DATAY0_REG  0x34
#define ADXL345_DATAZ0_REG  0x36
#define ADXL345_POWER_REG   0x2D

#define ADXL345_MEASURE_MODE 0x08
#define ADXL345_DEVID_VALUE  0xE5

bool acc_init(void);
void acc_calibrate(void);
bool acc_is_level(int16_t *x, int16_t *y);
void acc_read_xyz(int16_t *x, int16_t *y, int16_t *z);

#ifdef __cplusplus
}
#endif

#endif /* __ACC_DRV_H__ */
