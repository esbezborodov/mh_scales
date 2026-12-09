#include <stdint.h>
#include "hw_config.h"
#include "adc_drv.h"
#include "acc_drv.h"
#include "lcd_drv.h"
#include "mhscpu_gpio.h"
#include "delay.h"
#include "scale_math.h"

#define LOOP_MS         25
#define UI_PERIOD_MS    200

#define ADC_MIN_VALID   (-10000000L)
#define ADC_MAX_VALID   ( 10000000L)

static char    _line[17];
static char    _txt[17];
static int16_t x, y, z;


static void lcd_write_line(uint8_t row, const char *text)
{
    uint8_t col = 0;
    while (col < 16U && *text != '\0') {
        _line[col++] = *text++;
    }
    while (col < 16U) {
        _line[col++] = ' ';
    }
    _line[col] = '\0';
    lcd_setcursor(0, row);
    lcd_sendstring(_line);
}

/* Write the signed decimal value and return the position for its suffix. */
static char *format_kg_value(char *out, int32_t grams)
{
    uint32_t magnitude = (grams < 0) ? 0U - (uint32_t)grams : (uint32_t)grams;
    uint32_t whole = magnitude / 1000U;
    uint32_t fraction = magnitude % 1000U;
    char reversed[7];  /* Maximum whole part for an int32_t in grams is 2147483. */
    uint8_t count = 0;

    if (grams < 0) {
        *out++ = '-';
    }
    do {
        reversed[count++] = '0' + whole % 10U;
        whole /= 10U;
    } while (whole != 0U);
    do {
        *out++ = reversed[--count];
    } while (count != 0U);

    *out++ = '.';
    *out++ = '0' + fraction / 100U;
    *out++ = '0' + fraction / 10U % 10U;
    *out++ = '0' + fraction % 10U;
    *out = '\0';
    return out;
}

int main(void)
{
    uint16_t ui_accum  = UI_PERIOD_MS;
    uint32_t last_tare;

    hw_init();
    filter_reset();
    lcd_clear();
    last_tare = adc_get_tare();

    while (1)
    {
        uint32_t cur_tare = adc_get_tare();

        if (cur_tare != last_tare)
        {
            filter_reset();
            last_tare = cur_tare;
        }

        tare_flag = 0;
        zero_flag = 0;

        if (adc_is_new_data())
        {
            adc_clear_data_flag();
            int32_t raw = (int32_t)adc_get_data();
            if (raw >= ADC_MIN_VALID && raw <= ADC_MAX_VALID) { filter_add(raw); }
        }

        ui_accum += LOOP_MS;
        if (ui_accum >= UI_PERIOD_MS)
        {
            ui_accum = 0;
            acc_read_xyz(&x, &y, &z);

            if (!acc_is_level(&x, &y))
            {
                LED_ON();
                lcd_write_line(0, "NOT LEVEL!");
                lcd_write_line(1, "");
            }
            else
            {
                LED_OFF();

                loadcell_tare(cur_tare ? 0L : LOADCELL_ZERO_DEFAULT);

                if (cur_tare == 0) { lcd_write_line(0, "Z"); }
                else
                {
                    _txt[0] = 'T';
                    _txt[1] = ' ';
                    format_kg_value(_txt + 2, tare_weight_grams((int32_t)cur_tare));
                    lcd_write_line(0, _txt);
                }

                if (!filter_ready()) { lcd_write_line(1, "..."); }
                else
                {
                    int32_t avg = filter_get();

                    /* Автоподстройка нуля: убирает медленный уход нуля
                     * (компенсация дрейфа в пределах 5 г), чтобы на
                     * пустой платформе показывался ровно 0. */
                    zero_track_update(avg);

                    char *suffix = format_kg_value(_txt, get_weight_grams(avg));
                    *suffix++ = ' ';
                    *suffix++ = 'k';
                    *suffix++ = 'g';
                    *suffix = '\0';
                    lcd_write_line(1, _txt);
                }
            }
        }

        delay_ms(LOOP_MS);
    }
}

#ifdef  USE_FULL_ASSERT
/**
  * @brief  Reports the name of the source file and the source line number
  *         where the assert_param error has occurred.
  * @param  file: pointer to the source file name
  * @param  line: assert_param error line source number
  * @retval None
  */
void assert_failed(uint8_t* file, uint32_t line)
{
    (void)file;
    (void)line;
    for (;;) {
    }
}
#endif
