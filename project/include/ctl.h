#ifndef __CTL_H__
#define __CTL_H__

typedef enum
{
    CMD_NONE = 0,
    CMD_FREQ_UP,        /* 云端：增频 */
    CMD_FREQ_DOWN,      /* 云端：减频 */
    CMD_ON,             /* 云端：启动 */
    CMD_OFF             /* 云端：停机 */
} cmd_type_t;

/* MQTT 回调以后调这个投递命令；现在用键盘模拟 */
void  ctl_post_cmd(cmd_type_t c);

void *ctl_thread(void *arg);

#endif