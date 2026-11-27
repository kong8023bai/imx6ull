#include "../include/datasource.h"
#include "../include/config.h"
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <time.h>

#define PI 3.14159265358979323846

static double g_slow;      /* 慢变相位，模拟供液变化 */

static double g_theta;
static int    g_inited;

static float frand(float amp)
{
    return ((float)rand() / RAND_MAX * 2.0f - 1.0f) * amp;
}

int ds_init(void)
{
    g_theta  = 0.0;
    g_inited = 1;
    srand((unsigned)time(NULL));

    /* 打印理论面积，后面用来校验面积算法 */
    double area = (STROKE_MAX / 2.0) * LOAD_AMP * PI * cos(LOAD_PHASE);
    printf("[mock] 理论面积 = %.2f kN·m  (周期 %.1fs, %d 点/周期)\n",
           area, (double)CARD_CYCLE_SEC,
           (int)(CARD_CYCLE_SEC * 1000 / CARD_SAMPLE_MS));
    return 0;
}

int ds_read(struct msgdata *out)
{
    struct timespec ts = { 0, CARD_SAMPLE_MS * 1000000L };
    double s, p,amp;

    if (!g_inited) return -1;

    nanosleep(&ts, NULL);          /* 模拟传感器读取节奏 */
    amp = LOAD_AMP * (1.0 + MOCK_DRIFT_AMP * sin(g_slow));

    s = STROKE_MAX * (1.0 - cos(g_theta)) / 2.0;
    p = LOAD_MID
      + amp * sin(g_theta + LOAD_PHASE)
      + LOAD_2ND * sin(2.0 * g_theta);

    out->stroke   = (float)s + frand(NOISE_STROKE);
    out->pressure = (float)p + frand(NOISE_PRESSURE);
    if (out->stroke < 0.0f) out->stroke = 0.0f;

    g_theta += 2.0 * PI * CARD_SAMPLE_MS / 1000.0 / CARD_CYCLE_SEC;
    if (g_theta >= 2.0 * PI) g_theta -= 2.0 * PI;
    
    g_slow += 2.0 * PI * CARD_SAMPLE_MS / 1000.0 / MOCK_DRIFT_SEC;   /* ← 新增 */
    if (g_slow >= 2.0 * PI) g_slow -= 2.0 * PI;

    return 1;
}

void ds_deinit(void) { g_inited = 0; }