#ifndef ADC_DRV_H
#define ADC_DRV_H

#include <stdbool.h>
#include <stdint.h>

void adc_hw_init(void);
bool adc_read(int32_t *sample);
void adc_tare_current(void);
void adc_clear_tare(void);
bool adc_get_tare(int32_t *offset);

#endif
