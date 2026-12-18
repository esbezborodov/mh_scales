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
    int32_t last_tare = 0;
    bool was_tared = false;

    hw_init();
    filter_reset();
    lcd_clear();

    while (1)
    {
        int32_t cur_tare;
        bool tared = adc_get_tare(&cur_tare);

        if (tared != was_tared || cur_tare != last_tare)
        {
            filter_reset();
            last_tare = cur_tare;
            was_tared = tared;
        }

        int32_t raw;
        if (adc_read(&raw)) {
            filter_add(raw);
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

                loadcell_tare(tared ? cur_tare : LOADCELL_ZERO_DEFAULT);

                if (!tared) { lcd_write_line(0, "Z"); }
                else
                {
                    _txt[0] = 'T';
                    _txt[1] = ' ';
                    format_kg_value(_txt + 2, tare_weight_grams(cur_tare));
                    lcd_write_line(0, _txt);
                }

                if (!filter_ready()) { lcd_write_line(1, "..."); }
                else
                {
                    int32_t avg = filter_get();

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
void assert_failed(uint8_t* file, uint32_t line)
{
    (void)file;
    (void)line;
    for (;;) {
    }
}
#endif
