#ifndef __HW_CONFIG_H__
#define __HW_CONFIG_H__

#include "stdint.h"
#include "stdbool.h"
#include "misc.h"
#include "mhscpu.h"

#ifdef __cplusplus
extern "C" {
#endif

#define LED_ON()  GPIOB->IODR |= GPIO_Pin_7;
#define LED_OFF() GPIOB->IODR &= ~GPIO_Pin_7;
#define LED_BLK() GPIOB->IODR ^= GPIO_Pin_7;

extern bool tare_flag;
extern bool zero_flag;

void hw_init(void);

#ifdef __cplusplus
}
#endif

#endif /* __HW_CONFIG_H__ */
