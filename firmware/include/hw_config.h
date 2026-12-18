#ifndef __HW_CONFIG_H__
#define __HW_CONFIG_H__

#include "stdint.h"
#include "stdbool.h"
#include "misc.h"
#include "mhscpu.h"

#ifdef __cplusplus
extern "C" {
#endif

#define LED_ON()  (GPIOB->BSRR = GPIO_Pin_7)
#define LED_OFF() (GPIOB->BSRR = (uint32_t)GPIO_Pin_7 << 16)

void hw_init(void);

#ifdef __cplusplus
}
#endif

#endif
