#include "scale_math.h"

static int32_t zero_offset  = LOADCELL_ZERO_DEFAULT;
static float   scale_factor = 1.0f / LOADCELL_COUNTS_PER_GRAM;

/* Автоподстройка нуля (zero tracking).
 * zero_track_offset — накопленная коррекция ухода нуля (в отсчётах),
 * добавляется к zero_offset при расчёте веса. Хранится отдельно, т.к.
 * zero_offset перезаписывается из main каждый цикл. */
static int32_t zero_track_offset = 0;
static int32_t zt_prev_avg       = 0;
static uint8_t zt_prev_valid     = 0;

void loadcell_tare(int32_t raw_value)
{
    zero_offset = raw_value;
}

void loadcell_calibrate(int32_t raw_value, float known_weight_g)
{
    int32_t diff = raw_value - zero_offset;
    if (diff != 0)
    {
        scale_factor = known_weight_g / (float)diff;
    }
}

static int32_t buffer[FILTER_SIZE];
static uint8_t fill_index = 0;
static int32_t fill_sum   = 0;
static uint8_t is_full    = 0;

void filter_reset(void)
{
    fill_index = 0;
    fill_sum   = 0;
    is_full    = 0;

    /* Новый ноль/тара -> начинаем автоподстройку нуля заново. */
    zero_track_offset = 0;
    zt_prev_valid     = 0;
}

void filter_add(int32_t value)
{
    if (is_full)
    {
        fill_sum -= buffer[fill_index];
    }
    buffer[fill_index] = value;
    fill_sum += value;

    fill_index++;
    if (fill_index >= FILTER_SIZE)
    {
        fill_index = 0;
        is_full = 1;
    }
}

int32_t filter_get(void)
{
    uint8_t count = is_full ? FILTER_SIZE : fill_index;
    if (count == 0)
    {
        return 0;
    }
    return fill_sum / (int32_t)count;
}

uint8_t filter_ready(void)
{
    return is_full;
}

static int32_t round_grams(float w)
{
    if (w >= 0.0f)
    {
        return (int32_t)(w + 0.5f);
    }
    return (int32_t)(w - 0.5f);
}

void zero_track_update(int32_t raw_value)
{
    int32_t stable_counts = (int32_t)(ZERO_TRACK_STABLE_G * LOADCELL_COUNTS_PER_GRAM);
    int32_t d;
    float   w;
    float   aw;

    /* Первое измерение после сброса — только запоминаем опорное значение. */
    if (!zt_prev_valid)
    {
        zt_prev_avg   = raw_value;
        zt_prev_valid = 1;
        return;
    }

    d = raw_value - zt_prev_avg;
    if (d < 0) { d = -d; }
    zt_prev_avg = raw_value;

    /* Показание заметно меняется (ставят/снимают груз) — ноль не трогаем. */
    if (d > stable_counts)
    {
        return;
    }

    /* Устойчивое показание: если уход нуля в пределах полосы (<= 5 г),
     * подтягиваем ноль так, чтобы на пустой платформе было ровно 0.
     * Груз >= 10 г выходит за полосу и не обнуляется. */
    w  = get_weight(raw_value);
    aw = (w < 0.0f) ? -w : w;

    if (aw > 0.0f && aw <= ZERO_TRACK_BAND_G)
    {
        zero_track_offset = raw_value - zero_offset;
    }
}

float get_weight(int32_t raw_value)
{
    return (float)(raw_value - zero_offset - zero_track_offset) * scale_factor;
}

int32_t get_weight_grams(int32_t raw_value)
{
    return round_grams(get_weight(raw_value));
}

int32_t tare_weight_grams(int32_t raw_tare)
{
    return round_grams((float)(raw_tare - LOADCELL_ZERO_DEFAULT) * scale_factor);
}
