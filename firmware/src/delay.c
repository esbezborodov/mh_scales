#include "delay.h"

#include "mhscpu.h"
#include "mhscpu_sysctrl.h"

static uint32_t ticks_per_us;

void delay_init(void)
{
    SYSCTRL_ClocksTypeDef clocks;
    SYSCTRL_GetClocksFreq(&clocks);
    ticks_per_us = clocks.HCLK_Frequency / 1000000U;

    /* Free-running at HCLK. The delay uses the counter without a SysTick IRQ. */
    SysTick->LOAD = SysTick_LOAD_RELOAD_Msk;
    SysTick->VAL = 0;
    SysTick->CTRL = SysTick_CTRL_CLKSOURCE_Msk | SysTick_CTRL_ENABLE_Msk;
}

void delay_us(uint32_t us)
{
    /* Stay well below the 24-bit counter period at 80 MHz. */
    while (us != 0U) {
        uint32_t chunk_us = us > 1000U ? 1000U : us;
        uint32_t ticks = chunk_us * ticks_per_us;
        uint32_t start = SysTick->VAL;

        while (((start - SysTick->VAL) & SysTick_LOAD_RELOAD_Msk) < ticks) {
        }
        us -= chunk_us;
    }
}

void delay_ms(uint32_t ms)
{
    for (uint32_t elapsed = 0; elapsed < ms; ++elapsed) {
        delay_us(1000U);
    }
}
