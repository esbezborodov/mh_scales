#include "hw_config.h"
#include "adc_drv.h"
#include "acc_drv.h"
#include "delay.h"
#include "lcd_drv.h"
#include "mhscpu_i2c.h"
#include "mhscpu_gpio.h"

bool tare_flag;
bool zero_flag;

void hw_init(void)
{
  // clocks
  SYSCTRL_SYSCLKSourceSelect(SYSCTRL_SYSCLK_80MHz);
  SYSCTRL_HCLKConfig(SYSCTRL_HCLK_Div_None);
  SYSCTRL_PCLKConfig(SYSCTRL_PCLK_Div2);
  SYSCTRL_ClockEnable(SYSCTRL_Periph_GPIO | SYSCTRL_Periph_TIMER | SYSCTRL_Periph_I2C0, ENABLE);
  SYSCTRL_SoftReset(SYSCTRL_TIMER_RESET | SYSCTRL_I2C0_RESET);
  delay_init();
  // buttons
  GPIO_InitTypeDef GPIO_InitStruct;
  GPIO_InitStruct.GPIO_Pin      = GPIO_Pin_12 | GPIO_Pin_14;
  GPIO_InitStruct.GPIO_Drive    = GPIO_DRIVE_8mA;
  GPIO_InitStruct.GPIO_SlewRate = GPIO_SLEW_RATE_FAST;
  GPIO_InitStruct.GPIO_Remap    = GPIO_Remap_0;
  GPIO_InitStruct.GPIO_Mode     = GPIO_Mode_IN_FLOATING;
  GPIO_Init(GPIOA ,&GPIO_InitStruct);
  GPIO->INTP_TYPE_STA[0].INTP_TYPE = (0x02L << (12 << 1)) | (0x02L << (14 << 1));
  NVIC_InitTypeDef NVIC_InitStructure;
  NVIC_InitStructure.NVIC_IRQChannel = EXTI0_IRQn;
  NVIC_InitStructure.NVIC_IRQChannelPriority = 2;
  NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
  NVIC_Init(&NVIC_InitStructure);
  NVIC_EnableIRQ(EXTI0_IRQn);
  // led
  GPIO_InitStruct.GPIO_Pin      = GPIO_Pin_7;
  GPIO_InitStruct.GPIO_Drive    = GPIO_DRIVE_8mA;
  GPIO_InitStruct.GPIO_SlewRate = GPIO_SLEW_RATE_FAST;
  GPIO_InitStruct.GPIO_Remap    = GPIO_Remap_1;
  GPIO_InitStruct.GPIO_Mode     = GPIO_Mode_Out_PP;
  GPIO_Init(GPIOB, &GPIO_InitStruct);
  LED_OFF();
  // i2c
  GPIO_PinRemapConfig(GPIOA, GPIO_Pin_10 | GPIO_Pin_11, GPIO_Remap_0);
  I2C_InitTypeDef I2C_InitStruct;
  I2C_StructInit(&I2C_InitStruct);
  I2C_InitStruct.I2C_ClockSpeed = I2C_ClockSpeed_100KHz;
  I2C_InitStruct.I2C_Mode = I2C_Mode_Master;
  I2C_InitStruct.I2C_DutyCycle = I2C_DutyCycle_2;
  I2C_InitStruct.I2C_TargetAddress = 0;
  I2C_InitStruct.I2C_TargetAddressMode = I2C_TargetAddressMode_7bit;
  I2C_InitStruct.I2C_AcknowledgedAddress = I2C_AcknowledgedAddress_7bit;
  I2C_Init(I2C0,&I2C_InitStruct);
  I2C_Cmd(I2C0,ENABLE);
  // adc
  adc_hw_init();
  // lcd
  lcd_init(0x27);
  lcd_setcursor(1, 1);
  lcd_sendstring("fw V1 ZERO");
  lcd_setcursor(1, 0);
  // accelerometer
  acc_init();
}

void EXTI0_IRQHandler(void)
{
  uint32_t gpio_grp = GPIO->INTP_TYPE_STA[0].INTP_STA;

  if(gpio_grp & (1 << 12)) // zero
  {
    GPIO->INTP_TYPE_STA[0].INTP_STA |= (1 << 12);
    adc_set_tare(0);
    zero_flag = 0;
  }
  if(gpio_grp & (1 << 14)) // tare
  {
    GPIO->INTP_TYPE_STA[0].INTP_STA |= (1 << 14);
    uint32_t tare = adc_get_data() + adc_get_tare();
    adc_set_tare(tare);
    tare_flag = 1;
  }
}
