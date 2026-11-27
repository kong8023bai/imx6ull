#ifndef __APP_H__
#define __APP_H__

/* 启动业务系统：建库、建邮箱、注册 5 个线程、等待退出。
 * 阻塞直到 system_run_flag 归零（Ctrl+C 或 q）。
 * 调用前必须先完成 lv_init() + ui_init()。 */
int app_start(void);

#endif