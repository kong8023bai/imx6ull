#ifndef __DB_H__
#define __DB_H__

#include "linkqueue.h"

/* 一个完整冲程周期的汇总记录（对应文档第 9 节 stroke 表） */
struct stroke_rec
{
    long  ts_start;     /* 周期起始 unix 时间戳 */
    long  ts_end;       /* 周期结束 unix 时间戳 */
    float f_max;        /* 周期内最大载荷，kN */
    float f_min;        /* 周期内最小载荷，kN */
    float stroke;       /* 本周期冲程，m */
    float area;         /* 鞋带公式面积，kN·m */
    int   points;       /* 参与计算的点数 */
    int   reason;       /* 0=正常，非 0 见下 */
};

#define STROKE_OK         0   /* 正常闭合 */
#define STROKE_TRUNCATED  1   /* 点数超限被截断（疑似链路中断/传感器卡死） */

int  db_init(void);
int  db_insert(const struct msgdata *d);
int  db_insert_stroke(const struct stroke_rec *r);
void db_close(void);

#endif