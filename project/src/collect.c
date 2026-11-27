#include "../include/datasource.h"
#include "../include/mailbox.h"
#include "../include/common.h"
#include <stdio.h>
#include <string.h>
#include <time.h>
#include "../include/card.h"
#include "../include/inverter.h"

void *collect_thread(void *arg)
{
    struct msgdata d;

    memset(&d, 0, sizeof(d));
    d.id = 1;

    if (0 != ds_init())
    {
        printf("ds_init failed\n");
        return NULL;
    }

    while (system_run_flag)
    {
        if (1 != ds_read(&d)) continue;

        time_t sec = time(NULL);
        d.tim = *localtime(&sec);
        d.cnt++;
        d.area = g_card_last_area;      /* 最新算出的面积 */
        d.freq = g_cur_freq;         /* ← 改成读当前频率 */

        /* 采集完立刻分发，自己不干活 */
        send_mail_msg("collect", d, "show_data");
        send_mail_msg("collect", d, "save_data");
        send_mail_msg("collect", d, "net_data");
        /* 控制线程要的是面积，由显示模块算完再发，这里先不发 */
    }

    ds_deinit();
    printf("collect thread exit\n");
    return NULL;
}