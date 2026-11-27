#ifndef __DATASOURCE_H__
#define __DATASOURCE_H__

#include "linkqueue.h"

/* 初始化数据源，返回 0 成功 */
int  ds_init(void);

/* 取一个采样点：
 *   1  = 拿到数据
 *   0  = 暂时没数据
 *  <0  = 出错
 * 语义与"读串口"一致：内部最多阻塞一个采样周期 */
int  ds_read(struct msgdata *out);

void ds_deinit(void);

#endif