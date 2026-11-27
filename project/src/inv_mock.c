#include "../include/inverter.h"
#include "../include/config.h"
#include <stdio.h>
#include <unistd.h>

volatile float g_cur_freq = 0.0f;
static int g_run = 0;

int inv_init(void)
{
    g_cur_freq = 0.0f;
    g_run      = 0;
    printf("[inv] 模拟变频器已连接\n");
    return 0;
}

int inv_set_freq(float hz)
{
    if (hz < CTL_FREQ_MIN) hz = CTL_FREQ_MIN;
    if (hz > CTL_FREQ_MAX) hz = CTL_FREQ_MAX;
    if (hz == g_cur_freq)  return 0;

    usleep(20000);              /* 模拟 20ms 串口通信耗时 */
    g_cur_freq = hz;
    printf("[inv] 频率 -> %.1f Hz\n", hz);
    return 0;
}

float inv_get_freq(void) { return g_cur_freq; }

int inv_set_run(int run)
{
    if (run == g_run) return 0;
    g_run = run;
    printf("[inv] %s\n", run ? "启动" : "停机");
    return 0;
}

int inv_get_run(void) { return g_run; }

void inv_deinit(void)
{
    printf("[inv] 已断开\n");
}