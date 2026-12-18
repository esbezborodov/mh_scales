#include "adc_drv.h"
#include "hw_config.h"
#include "mhscpu_gpio.h"
#include "mhscpu_timer.h"

#define ADC_CLK_PIN GPIO_Pin_5
#define ADC_DATA_PIN GPIO_Pin_6
#define ADC_DATA_EXTI_MASK (3U << (6U * 2U))
#define ADC_DATA_FALLING_EDGE (2U << (6U * 2U))
#define ADC_TIMER_HZ 100000U
#define ADC_HALF_CYCLES (25U * 2U)

static volatile uint8_t half_cycles;
static volatile uint32_t shift_register;
static volatile int32_t latest_sample;
static volatile bool sample_valid;
static volatile bool sample_pending;
static volatile int32_t tare_offset;
static volatile bool tare_active;

static bool data_ready(void)
{
    return ((GPIOB->IODR >> 16) & ADC_DATA_PIN) == 0U;
}

static void arm_data_ready_irq(bool check_ready)
{
    GPIO->INTP_TYPE_STA[1].INTP_STA = ADC_DATA_PIN;
    NVIC_ClearPendingIRQ(EXTI1_IRQn);
    GPIO->INTP_TYPE_STA[1].INTP_TYPE =
        (GPIO->INTP_TYPE_STA[1].INTP_TYPE & ~ADC_DATA_EXTI_MASK) | ADC_DATA_FALLING_EDGE;

    /* DOUT may already be low after an MCU reset. */
    if (check_ready && data_ready()) {
        NVIC_SetPendingIRQ(EXTI1_IRQn);
    }
    NVIC_EnableIRQ(EXTI1_IRQn);
}

void adc_hw_init(void)
{
    GPIO_InitTypeDef gpio;
    gpio.GPIO_Pin = ADC_CLK_PIN;
    gpio.GPIO_Drive = GPIO_DRIVE_8mA;
    gpio.GPIO_SlewRate = GPIO_SLEW_RATE_FAST;
    gpio.GPIO_Remap = GPIO_Remap_1;
    gpio.GPIO_Mode = GPIO_Mode_IN_FLOATING;
    /* Preload PD_SCK low before enabling its output. */
    GPIOB->OEN |= ADC_CLK_PIN;
    GPIOB->BSRR = (uint32_t)ADC_CLK_PIN << 16;
    GPIO_Init(GPIOB, &gpio);
    GPIOB->OEN &= ~(uint32_t)ADC_CLK_PIN;

    gpio.GPIO_Pin = ADC_DATA_PIN;
    gpio.GPIO_Mode = GPIO_Mode_IPU;
    GPIO_Init(GPIOB, &gpio);

    SYSCTRL_ClocksTypeDef clocks;
    SYSCTRL_GetClocksFreq(&clocks);

    TIM_InitTypeDef timer;
    timer.TIMx = TIM_0;
    timer.TIM_Period = clocks.PCLK_Frequency / ADC_TIMER_HZ;
    TIM_Init(TIMM0, &timer);

    NVIC_DisableIRQ(TIM0_0_IRQn);
    NVIC_DisableIRQ(EXTI1_IRQn);
    NVIC_SetPriority(TIM0_0_IRQn, 0);
    NVIC_SetPriority(EXTI1_IRQn, 1);
    TIM_ClearITPendingBit(TIMM0, TIM_0);
    NVIC_ClearPendingIRQ(TIM0_0_IRQn);

    half_cycles = 0;
    shift_register = 0;
    latest_sample = 0;
    sample_valid = false;
    sample_pending = false;
    tare_offset = 0;
    tare_active = false;

    arm_data_ready_irq(true);
}

void EXTI1_IRQHandler(void)
{
    GPIO->INTP_TYPE_STA[1].INTP_STA = ADC_DATA_PIN;
    if (half_cycles != 0U || !data_ready()) {
        return;
    }

    NVIC_DisableIRQ(EXTI1_IRQn);
    GPIO->INTP_TYPE_STA[1].INTP_TYPE &= ~ADC_DATA_EXTI_MASK;

    shift_register = 0;
    half_cycles = ADC_HALF_CYCLES;
    TIM_ClearITPendingBit(TIMM0, TIM_0);
    NVIC_ClearPendingIRQ(TIM0_0_IRQn);
    TIM_Cmd(TIMM0, TIM_0, ENABLE);
    NVIC_EnableIRQ(TIM0_0_IRQn);
}

void TIM0_0_IRQHandler(void)
{
    TIM_ClearITPendingBit(TIMM0, TIM_0);
    if (half_cycles == 0U) {
        return;
    }

    if ((half_cycles & 1U) == 0U) {
        GPIOB->BSRR = ADC_CLK_PIN;
    } else {
        /* Sample only the first 24 pulses. Pulse 25 selects channel A, gain 128. */
        if (half_cycles > 1U) {
            uint32_t bit = (GPIOB->IODR >> 16) & ADC_DATA_PIN;
            shift_register = (shift_register << 1) | (bit != 0U);
        }
        GPIOB->BSRR = (uint32_t)ADC_CLK_PIN << 16;
    }

    if (--half_cycles == 0U) {
        TIM_Cmd(TIMM0, TIM_0, DISABLE);
        NVIC_DisableIRQ(TIM0_0_IRQn);

        /* DOUT must return high on pulse 25. Reject a stuck-low frame. */
        if (!data_ready()) {
            /* The HX711 transmits a signed 24-bit two's-complement value. */
            latest_sample = (int32_t)(shift_register & 0x7FFFFFU) -
                            (int32_t)(shift_register & 0x800000U);
            sample_valid = true;
            sample_pending = true;
        } else {
            sample_valid = false;
            sample_pending = false;
        }

        arm_data_ready_irq(false);
    }
}

bool adc_read(int32_t *sample)
{
    uint32_t primask = __get_PRIMASK();
    __disable_irq();

    bool available = sample_pending;
    if (available) {
        *sample = latest_sample;
        sample_pending = false;
    }

    __set_PRIMASK(primask);
    return available;
}

void adc_tare_current(void)
{
    uint32_t primask = __get_PRIMASK();
    __disable_irq();

    if (sample_valid) {
        tare_offset = latest_sample;
        tare_active = true;
    }

    __set_PRIMASK(primask);
}

void adc_clear_tare(void)
{
    uint32_t primask = __get_PRIMASK();
    __disable_irq();
    tare_offset = 0;
    tare_active = false;
    __set_PRIMASK(primask);
}

bool adc_get_tare(int32_t *offset)
{
    uint32_t primask = __get_PRIMASK();
    __disable_irq();
    *offset = tare_offset;
    bool active = tare_active;
    __set_PRIMASK(primask);
    return active;
}
