#include "hw_config.h"
#include "mhscpu_timer.h"
#include <stdint.h>

//--------------------------------------------------------------------------

// Choose ADC gain
#define ADC_GAIN_128
//#define ADC_GAIN_32
//#define ADC_GAIN_64

// ADC IO pins
#define ADC_DATA_PORT      GPIOB
#define ADC_DATA_PIN       GPIO_Pin_6
#define ADC_DATA_DRIVE     GPIO_DRIVE_8mA
#define ADC_DATA_SLEW_RATE GPIO_SLEW_RATE_FAST
#define ADC_DATA_REMAP     GPIO_Remap_1
#define ADC_DATA_MODE      GPIO_Mode_IPU

#define ADC_CLK_PORT      GPIOB
#define ADC_CLK_PIN       GPIO_Pin_5
#define ADC_CLK_DRIVE     GPIO_DRIVE_8mA
#define ADC_CLK_SLEW_RATE GPIO_SLEW_RATE_FAST
#define ADC_CLK_REMAP     GPIO_Remap_1
#define ADC_CLK_MODE      GPIO_Mode_Out_PP

// External interrupt
#define INT_TYPE_STA_PORTA 0
#define INT_TYPE_STA_PORTB 1

#define INT_TYPE_NONE 0x00L
#define INT_TYPE_RISING_EDGE 0x01L
#define INT_TYPE_FALLING_EDGE 0x02L
#define INT_TYPE_BOTH_EDGES 0x03L

// External interrupt pin description
#define INT_PORT_DEF INT_TYPE_STA_PORTB
#define INT_PIN_NUM 6

// NVIC external interrupt defines
#define NVIC_EXTINT_IRQ_NUM EXTI1_IRQn
#define NVIC_EXTINT_IRQ_PRIOIITY 1

// Timer period ~10 us
#define ADC_TIMER_DIV 100000

//--------------------------------------------------------------------------

static volatile uint8_t _adc_cycles;

#ifdef ADC_GAIN_128
#define ADC_CYCLES_DEFAULT_VALUE (25 << 1)
#endif

#ifdef ADC_GAIN_32
#define ADC_CYCLES_DEFAULT_VALUE (26 << 1)
#endif

#ifdef ADC_GAIN_64
#define ADC_CYCLES_DEFAULT_VALUE (27 << 1)
#endif

#define ADC_RES_LENGTH 4

static volatile uint32_t _adc_tare;
static volatile uint32_t _adc_result;
static volatile uint8_t  _adc_resfin_idx;
static volatile uint32_t _adc_resfin_dat[ADC_RES_LENGTH] = {0x01111111, 0x02222222, 0x03333333, 0x04444444};

static volatile uint8_t _adc_newdata_flag;


//--------------------------------------------------------------------------

void adc_hw_init(void)
{
	GPIO_InitTypeDef GPIO_InitStruct;

	// Init CLK pin
	GPIO_InitStruct.GPIO_Pin      = ADC_CLK_PIN;
	GPIO_InitStruct.GPIO_Drive    = ADC_CLK_DRIVE;
	GPIO_InitStruct.GPIO_SlewRate = ADC_CLK_SLEW_RATE;
	GPIO_InitStruct.GPIO_Remap    = ADC_CLK_REMAP;
    GPIO_InitStruct.GPIO_Mode     = ADC_CLK_MODE;
	GPIO_Init(ADC_CLK_PORT,&GPIO_InitStruct);

	// Init DATA pin
	GPIO_InitStruct.GPIO_Pin      = ADC_DATA_PIN;
	GPIO_InitStruct.GPIO_Drive    = ADC_DATA_DRIVE;
	GPIO_InitStruct.GPIO_SlewRate = ADC_DATA_SLEW_RATE;
	GPIO_InitStruct.GPIO_Remap    = ADC_DATA_REMAP;
    GPIO_InitStruct.GPIO_Mode     = ADC_DATA_MODE;
	GPIO_Init(ADC_DATA_PORT,&GPIO_InitStruct);

	// Init external interrupt on PORT
	GPIO->INTP_TYPE_STA[INT_PORT_DEF].INTP_TYPE = (INT_TYPE_FALLING_EDGE) << (INT_PIN_NUM << 1); // falling edge

	NVIC_InitTypeDef NVIC_InitStructure;

	NVIC_InitStructure.NVIC_IRQChannel = NVIC_EXTINT_IRQ_NUM;
	NVIC_InitStructure.NVIC_IRQChannelPriority = NVIC_EXTINT_IRQ_PRIOIITY;
	NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
	NVIC_Init(&NVIC_InitStructure);

	// Get PCLK Frequency
	SYSCTRL_ClocksTypeDef clocks;

	SYSCTRL_GetClocksFreq(&clocks);

	// Init timer
	TIM_InitTypeDef TIM_InitStruct;

	TIM_InitStruct.TIM_Period = clocks.PCLK_Frequency / ADC_TIMER_DIV;  // 18-19 us
	TIM_InitStruct.TIMx = TIM_0;
	TIM_Init(TIMM0, &TIM_InitStruct);

	NVIC_InitStructure.NVIC_IRQChannel = TIM0_0_IRQn;
	NVIC_InitStructure.NVIC_IRQChannelPriority = 0;
	NVIC_InitStructure.NVIC_IRQChannelCmd = DISABLE;
	NVIC_Init(&NVIC_InitStructure);

	_adc_tare = 0;
	_adc_result = 0;
	_adc_cycles = ADC_CYCLES_DEFAULT_VALUE;
	TIM_Cmd(TIMM0,TIM_0,ENABLE);
	__NVIC_EnableIRQ(TIM0_0_IRQn);
}

//--------------------------------------------------------------------------

void TIM0_0_IRQHandler(void) //for clocks
{
    if (_adc_cycles & 0x01)
    {
		_adc_result <<= 1;
		if ( (uint16_t)(ADC_DATA_PORT->IODR >> 16) & ADC_DATA_PIN) { _adc_result++; }
		ADC_CLK_PORT->BSRR = (ADC_CLK_PIN << 16); // clear CLK
	}
	else { ADC_CLK_PORT->BSRR = ADC_CLK_PIN; } // set CLK

  _adc_cycles--;

  if (!_adc_cycles)
		{
#ifdef ADC_GAIN_128
			_adc_result >>= 1;
#endif

#ifdef ADC_GAIN_32
			_adc_result >>= 2;
#endif

#ifdef ADC_GAIN_64
			_adc_result >>= 3;
#endif
			_adc_newdata_flag = 1;
			_adc_resfin_dat[_adc_resfin_idx] = _adc_result;
			_adc_resfin_idx++;
			if (_adc_resfin_idx >= ADC_RES_LENGTH) { _adc_resfin_idx = 0; }

			TIM_Cmd(TIMM0,TIM_0,DISABLE);
			__NVIC_DisableIRQ(TIM0_0_IRQn);

			GPIO->INTP_TYPE_STA[INT_PORT_DEF].INTP_TYPE = (INT_TYPE_FALLING_EDGE) << (INT_PIN_NUM << 1); // falling edge
			GPIO->INTP_TYPE_STA[INT_PORT_DEF].INTP_STA |= (1 << INT_PIN_NUM); // Clear INT flag
			__NVIC_EnableIRQ(EXTI1_IRQn);
		}

	TIM_ClearITPendingBit(TIMM0, TIM_0);
}

//------------------------------------------------------------------------------------------------------------------

void EXTI1_IRQHandler(void)
{

	if (!_adc_cycles)
	{
		__NVIC_DisableIRQ(EXTI1_IRQn);
		GPIO->INTP_TYPE_STA[INT_PORT_DEF].INTP_TYPE = (INT_TYPE_NONE) << (INT_PIN_NUM << 1); // off

		_adc_cycles = ADC_CYCLES_DEFAULT_VALUE;
		_adc_result = 0;
		TIM_Cmd(TIMM0,TIM_0,ENABLE);
		__NVIC_EnableIRQ(TIM0_0_IRQn);
	}

	GPIO->INTP_TYPE_STA[INT_PORT_DEF].INTP_STA |= (1 << INT_PIN_NUM); // Clear INT flag
}

//------------------------------------------------------------------------------------------------------------------

uint8_t adc_is_new_data(void)
{
	if (_adc_newdata_flag) { return 1; }
	return 0;
}

//------------------------------------------------------------------------------------------------------------------

void adc_clear_data_flag(void)
{
	_adc_newdata_flag = 0;
}

//------------------------------------------------------------------------------------------------------------------

static volatile uint8_t _adc_copy_data_idx = 0;

uint32_t adc_get_data(void)
{
 uint32_t res = 0;

  res = _adc_resfin_dat[_adc_copy_data_idx];
	_adc_copy_data_idx++;
	if (_adc_copy_data_idx >= ADC_RES_LENGTH) { _adc_copy_data_idx = 0; }

  return res - _adc_tare;
}

//------------------------------------------------------------------------------------------------------------------

void adc_set_tare(uint32_t tare)
{
	_adc_tare = tare;
}

//------------------------------------------------------------------------------------------------------------------

uint32_t adc_get_tare(void)
{
	return _adc_tare;
}

//------------------------------------------------------------------------------------------------------------------
