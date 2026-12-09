#include "stdint.h"

void adc_hw_init(void);
uint32_t adc_get_data(void);
uint8_t adc_is_new_data(void);
void adc_clear_data_flag(void);
uint32_t adc_get_tare(void);
void adc_set_tare(uint32_t tare);
