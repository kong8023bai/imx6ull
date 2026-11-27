#ifndef __INVERTER_H__
#define __INVERTER_H__

/* 当前工作频率，采集线程打包时带上 */
extern volatile float g_cur_freq;

int   inv_init(void);
int   inv_set_freq(float hz);
float inv_get_freq(void);
int   inv_set_run(int run);      /* 1=启动 0=停机 */
int   inv_get_run(void);
void  inv_deinit(void);

#endif