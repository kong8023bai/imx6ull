#ifndef __CARD_H__
#define __CARD_H__

#include "config.h"
#include <time.h>

typedef struct card
{
    float x[CARD_MAX_POINTS];   /* 冲程，m  */
    float y[CARD_MAX_POINTS];   /* 压力，kN */
    int   n;                    /* 当前点数 */
    int   recording;            /* 1=正在收集一个周期 */
    int   forced;               /* 1=点数超限被强制截断 */
    float area;                 /* 面积，kN·m，仅在返回 1 时有效 */

    /* ---- 周期汇总（写 stroke 表用）---- */
    time_t ts_start;            /* 周期起点 */
    time_t ts_end;              /* 周期终点 */
    float  f_max;               /* 周期内最大载荷 kN */
    float  f_min;               /* 周期内最小载荷 kN */
    float  stroke_max;          /* 周期内最大位移 m */
} card_t;

void  card_reset(card_t *c);

/* 喂一个采样点。
 *  返回 1 = 一个完整周期结束，c->area 可用
 *  返回 0 = 还在收集中（或还没到起点）
 * 内部用状态机判断周期，不依赖外部计时 */
int   card_feed(card_t *c, float stroke, float pressure,time_t ts);

/* 鞋带公式求闭合多边形面积，单位 kN·m */
float card_area(const card_t *c);
/* 最近一个周期的面积，采集线程打包时带上 */
extern volatile float g_card_last_area;

#endif