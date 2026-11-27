#include "../include/ctl.h"
#include "../include/inverter.h"
#include "../include/mailbox.h"
#include "../include/common.h"
#include "../include/config.h"
#include <stdio.h>
#include <math.h>
#include <pthread.h>

#define CMD_QUEUE_LEN 8

static cmd_type_t     g_cmdq[CMD_QUEUE_LEN];
static int            g_head = 0, g_tail = 0;
static pthread_mutex_t g_cmd_mtx = PTHREAD_MUTEX_INITIALIZER;

void ctl_post_cmd(cmd_type_t c)
{
    pthread_mutex_lock(&g_cmd_mtx);
    {
        int next = (g_head + 1) % CMD_QUEUE_LEN;
        if (next != g_tail)              /* 队列满则丢弃新命令 */
        {
            g_cmdq[g_head] = c;
            g_head = next;
        }
    }
    pthread_mutex_unlock(&g_cmd_mtx);
}

static int ctl_take_cmd(cmd_type_t *out)
{
    int ok = 0;
    pthread_mutex_lock(&g_cmd_mtx);
    if (g_tail != g_head)
    {
        *out   = g_cmdq[g_tail];
        g_tail = (g_tail + 1) % CMD_QUEUE_LEN;
        ok = 1;
    }
    pthread_mutex_unlock(&g_cmd_mtx);
    return ok;
}

static float clampf(float v, float lo, float hi)
{
    if (v < lo) return lo;
    if (v > hi) return hi;
    return v;
}

void *ctl_thread(void *arg)
{
    struct msgdata d;
    char from[32];
    float freq      = INV_FREQ_DEFAULT;
    float area_prev = 0.0f;
    int   cycles    = 0;
    int   run       = 1;
    cmd_type_t c;

    inv_init();
    inv_set_freq(freq);
    inv_set_run(run);

    while (system_run_flag)
    {
        if (0 != recv_mail_msg(&d, from)) continue;

        /* ============ 1. OneNET 命令优先 ============ */
        if (ctl_take_cmd(&c))
        {
            switch (c)
            {
            case CMD_FREQ_UP:   freq += CTL_FREQ_STEP; break;
            case CMD_FREQ_DOWN: freq -= CTL_FREQ_STEP; break;
            case CMD_ON:        run   = 1;             break;
            case CMD_OFF:       run   = 0;             break;
            default: break;
            }
            freq = clampf(freq, CTL_FREQ_MIN, CTL_FREQ_MAX);

            printf("[ctrl] 执行云端命令，频率=%.1fHz 运行=%d\n", freq, run);

            inv_set_run(run);
            inv_set_freq(freq);

            cycles    = 0;
            area_prev = d.area;
            continue;                 /* 命令优先，本次不做趋势判断 */
        }

        /* ============ 2. 无命令 → 按面积趋势 ============ */
        if (area_prev <= 0.0f)
        {
            area_prev = d.area;       /* 第一个周期只做基准 */
            continue;
        }

        {
            float delta = d.area - area_prev;
            float now   = d.area;

            area_prev = now;

            if (++cycles < CTL_MIN_CYCLES) continue;

            if (fabsf(delta) < CTL_DEADBAND)
            {
                printf("[ctrl] 面积 %.2f (%+.2f) 在死区内，保持 %.1fHz\n",
                       now, delta, freq);
                cycles = 0;
                continue;
            }

            freq += (delta > 0.0f) ? CTL_FREQ_STEP : -CTL_FREQ_STEP;
            freq  = clampf(freq, CTL_FREQ_MIN, CTL_FREQ_MAX);

            printf("[ctrl] 面积 %.2f (%+.2f)，频率 -> %.1fHz\n", now, delta, freq);

            inv_set_freq(freq);
            cycles = 0;
        }
    }

    inv_set_run(0);
    inv_deinit();
    printf("ctrl thread exit\n");
    return NULL;
}