#ifndef SCALE_MATH_H
#define SCALE_MATH_H

#include <stdint.h>

/* Two-point calibration: 118983 counts at 0 g and 326430 counts at 1000 g. */
#define LOADCELL_ZERO_DEFAULT       118983L
#define LOADCELL_COUNTS_PER_GRAM    207.447f
#define FILTER_SIZE                 6
#define ZERO_TRACK_BAND_G           5.0f
#define ZERO_TRACK_STABLE_G         1.0f

void loadcell_tare(int32_t raw_value);
void loadcell_calibrate(int32_t raw_value, float known_weight_g);

void filter_reset(void);
void filter_add(int32_t value);
int32_t filter_get(void);
uint8_t filter_ready(void);

void zero_track_update(int32_t raw_value);
float get_weight(int32_t raw_value);
int32_t get_weight_grams(int32_t raw_value);
int32_t tare_weight_grams(int32_t raw_tare);

#endif
