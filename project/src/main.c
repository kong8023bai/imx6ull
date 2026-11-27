#ifdef WITH_LVGL
#include "ui/ui.h"          /* 端口的 ui/，靠 Makefile 的 -I$(LVGL_DIR) 找到 */
#include "../include/inverter.h"
#endif
#include <stdio.h>
#include <string.h>
#include <signal.h>
#include <unistd.h>
#include "../include/common.h"
#include "../include/mailbox.h"
#include "../include/card.h"
#include "../include/db.h"
#include "../include/ctl.h"
#include "../include/app.h"
#include "../include/mqtt.h"

volatile int system_run_flag = 1;
static Link_t *pmail = NULL;

void *collect_thread(void *arg);      /* collect.c */

static void on_signal(int sig)
{
    (void)sig;
    system_run_flag = 0;
    if (pmail) mailbox_stop(pmail);   /* sem_post 是异步信号安全的 */
}

#ifdef WITH_LVGL
static void on_ui_button(int id)
{
    switch (id)
    {
    case UI_BTN_START: ctl_post_cmd(CMD_ON);        break;
    case UI_BTN_STOP:  ctl_post_cmd(CMD_OFF);       break;
    case UI_BTN_DOWN:  ctl_post_cmd(CMD_FREQ_DOWN); break;
    case UI_BTN_UP:    ctl_post_cmd(CMD_FREQ_UP);   break;
    default: break;
    }
}
#endif

static void *show_thread(void *arg)
{
    struct msgdata d;
    char from[32];
    card_t card;
    int cycle = 0;
    float v_press = 0.0f, v_stroke = 0.0f, v_area = 0.0f, v_freq = 0.0f;

#ifdef WITH_LVGL
    uint32_t last_ui = 0, last_clk = 0;
#endif

    card_reset(&card);

    while (system_run_flag)
    {
        int got;

#ifdef WITH_LVGL
        got = (0 == recv_mail_msg_timeout(&d, from, 15));
#else
        got = (0 == recv_mail_msg(&d, from));
#endif

        if (got)
        {
            struct tm tmv = d.tim;
            time_t   now;

            tmv.tm_isdst = -1;
            now = mktime(&tmv);

            v_press  = d.pressure;
            v_stroke = d.stroke;
            v_freq   = d.freq;

            if (1 == card_feed(&card, d.stroke, d.pressure, now))
            {
                ++cycle;
                v_area = card.area;

                printf("[card] #%d  points=%3d  area=%7.2f kN·m%s\n",
                       cycle, card.n, card.area,
                       card.forced ? "  [截断]" : "");

                {
                    struct stroke_rec sr;

                    sr.ts_start = (long)card.ts_start;
                    sr.ts_end   = (long)card.ts_end;
                    sr.f_max    = card.f_max;
                    sr.f_min    = card.f_min;
                    sr.stroke   = card.stroke_max;
                    sr.area     = card.area;
                    sr.points   = card.n;
                    sr.reason   = card.forced ? STROKE_TRUNCATED : STROKE_OK;

                    db_insert_stroke(&sr);
                }

#ifdef WITH_LVGL
                ui_update_card(card.x, card.y, card.n);
#endif

                d.area = card.area;
                send_mail_msg("show_data", d, "ctrl_data");
            }
        }

#ifdef WITH_LVGL
        {
            uint32_t ms = lv_tick_get();

            /* 数值 4Hz 刷新 */
            if (ms - last_ui >= 250)
            {
                last_ui = ms;
                ui_set_values(v_press, v_stroke, v_area, v_freq);
                ui_set_run(inv_get_run());
                ui_set_net(1);
            }

            /* 时钟 1Hz */
            if (ms - last_clk >= 1000)
            {
                char      b[16];
                time_t    t = time(NULL);
                struct tm tmv;

                localtime_r(&t, &tmv);
                snprintf(b, sizeof(b), "%02d:%02d:%02d",
                         tmv.tm_hour, tmv.tm_min, tmv.tm_sec);
                lv_label_set_text(ui_TimeLabel, b);
                last_clk = ms;
            }

            lv_timer_handler();
        }
#endif
    }

    printf("show thread exit\n");
    return NULL;
}

/* 占位线程：必须真的把消息取走，否则队列无限增长 */
/*static void *drain_thread(void *arg)
{
    struct msgdata d;
    char from[32];
    while (system_run_flag) recv_mail_msg(&d, from);
    return NULL;
}*/

static void *save_thread(void *arg)
{
    struct msgdata d;
    char from[32];
    int n = 0;

    while (system_run_flag)
    {
        if (0 != recv_mail_msg(&d, from)) continue;
        if ((n++ % DB_SAMPLE_DIV) != 0) continue;   /* 20:1 降采样 */
        db_insert(&d);
    }

    printf("save thread exit\n");
    return NULL;
}

static void *stdin_cmd_thread(void *arg)
{
    char line[64];

    printf("[cmd] 键盘模拟云端命令：u=增频 d=减频 o=启动 f=停机 q=退出\n");

    while (system_run_flag)
    {
        if (NULL == fgets(line, sizeof(line), stdin))
        {
            usleep(100000);        /* 非交互输入时避免空转 */
            continue;
        }
        switch (line[0])
        {
        case 'u': ctl_post_cmd(CMD_FREQ_UP);   break;
        case 'd': ctl_post_cmd(CMD_FREQ_DOWN); break;
        case 'o': ctl_post_cmd(CMD_ON);        break;
        case 'f': ctl_post_cmd(CMD_OFF);       break;
        case 'q': system_run_flag = 0;         break;
        default: break;
        }
    }
    return NULL;
}

static void *net_thread(void *arg)
{
    struct msgdata d;
    char from[32];
    uint32_t last_tx = 0;
    int      backoff = 1;

    while (system_run_flag)
    {
        /* 未连接 → 重连，指数退避 1/2/4/.../30 秒 */
        if (!mqtt_is_connected())
        {
            printf("[mqtt] connecting...\n");
            if (0 != mqtt_init())
            {
                printf("[mqtt] retry in %ds\n", backoff);
                sleep(backoff);
                if (backoff < 30) backoff *= 2;
                continue;
            }
            backoff = 1;
            last_tx = 0;
        }

        if (0 != recv_mail_msg_timeout(&d, from, 200)) continue;

        /* 1Hz 上报：OneNET 免费版按消息数计费，20Hz 会瞬间刷爆 */
        {
            uint32_t ms = lv_tick_get();
            if (ms - last_tx < 1000U) continue;
            last_tx = ms;
        }

        mqtt_report(d.pressure, d.stroke, d.area, d.freq);
    }

    mqtt_deinit();
    printf("net thread exit\n");
    return NULL;
}

int app_start(void)
{
    struct sigaction sa;

    memset(&sa, 0, sizeof(sa));
    sa.sa_handler = on_signal;
    sigaction(SIGINT,  &sa, NULL);
    sigaction(SIGTERM, &sa, NULL);

    if (0 != db_init()) return -1;

    #ifdef WITH_LVGL
    ui_set_button_cb(on_ui_button);
    #endif

    pmail = create_mailbox_system();
    if (NULL == pmail) return -1;

    /* 先注册"消费者"，最后注册"生产者 collect" */
    register_thread_mailbox(pmail, "show_data", show_thread);
    register_thread_mailbox(pmail, "save_data", save_thread);
    register_thread_mailbox(pmail, "net_data",  net_thread);
    register_thread_mailbox(pmail, "ctrl_data", ctl_thread);
    register_thread_mailbox(pmail, "collect",   collect_thread);

    pthread_t tid_cmd;
    if (0 == pthread_create(&tid_cmd, NULL, stdin_cmd_thread, NULL))
        pthread_detach(tid_cmd);

    printf("running, Ctrl+C to quit\n");
    while (system_run_flag) usleep(100000);

    mailbox_stop(pmail);
    destroy_mailbox(pmail);
    db_close();
    printf("bye\n");
    return 0;
}

/* 工程单独构建（PC 联调）时用。
 * 接进 LVGL 端口后由端口的 main() 调用 app_start()，
 * 编译时加 -DNO_STANDALONE_MAIN 把这个 main 关掉。 */
#ifndef NO_STANDALONE_MAIN
int main(void)
{
    return app_start();
}
#endif