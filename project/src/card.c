#include "../include/card.h"
#include <math.h>

volatile float g_card_last_area = 0.0f;

void card_reset(card_t *c)
{
    c->n          = 0;
    c->recording  = 0;
    c->forced     = 0;
    c->area       = 0.0f;
    c->ts_start   = 0;
    c->ts_end     = 0;
    c->f_max      = 0.0f;
    c->f_min      = 0.0f;
    c->stroke_max = 0.0f;
}

float card_area(const card_t *c)
{
    double sum = 0.0;
    int i;

    if (c->n < 3) return 0.0f;

    for (i = 0; i < c->n; i++)
    {
        int j = (i + 1) % c->n;          /* 最后一点自动连回第一点，闭合成环 */
        sum += (double)c->x[i] * (double)c->y[j]
             - (double)c->x[j] * (double)c->y[i];
    }

    return (float)fabs(sum) / 2.0f;      /* 取绝对值，方向反了也不影响 */
}

int card_feed(card_t *c, float stroke, float pressure, time_t ts)
{
    if (stroke < 0.0f) stroke = 0.0f;    /* 噪声可能压到负值 */

    /* 状态一：等待冲程离开零点 */
    if (!c->recording)
    {
        if (stroke > CARD_START_STROKE)
        {
            c->recording  = 1;
            c->forced     = 0;
            c->n          = 0;
            c->area       = 0.0f;
            c->ts_start   = ts;
            c->ts_end     = 0;
            c->f_max      = pressure;
            c->f_min      = pressure;
            c->stroke_max = stroke;
            c->x[c->n]    = stroke;
            c->y[c->n]    = pressure;
            c->n++;
        }
        return 0;
    }

    /* 状态二：收集中 */
    if (c->n < CARD_MAX_POINTS)
    {
        c->x[c->n] = stroke;
        c->y[c->n] = pressure;
        c->n++;

        if (pressure > c->f_max)      c->f_max = pressure;
        if (pressure < c->f_min)      c->f_min = pressure;
        if (stroke   > c->stroke_max) c->stroke_max = stroke;
    }

    /* 回到零点 → 一个周期结束 */
    if (stroke < CARD_END_STROKE && c->n >= CARD_MIN_POINTS)
    {
        c->recording = 0;
        c->ts_end    = ts;
        c->area      = card_area(c);
        g_card_last_area = c->area;
        return 1;
    }

    /* 点数爆了还没回零（传感器卡死/通信中断）→ 强制结算 */
    if (c->n >= CARD_MAX_POINTS)
    {
        c->recording = 0;
        c->ts_end    = ts;
        c->forced    = 1;
        c->area      = card_area(c);
        g_card_last_area = c->area;
        return 1;
    }

    return 0;
}