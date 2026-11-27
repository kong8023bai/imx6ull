// 示功图自绘控件（LVGL 8.3.11）
// 与 SquareLine Studio 无关：在 SquareLine 里放一个空 Panel，
// 导出后调一次 card_create(parent, x, y, w, h) 即可。
//
// 注意：本文件不在 SquareLine 的导出清单里，重新导出不会被覆盖，
// 但需要手动加进 CMakeLists.txt / Makefile。

#ifndef __CARD_WIDGET_H__
#define __CARD_WIDGET_H__

#ifdef __cplusplus
extern "C" {
#endif

#include "lvgl/lvgl.h"

lv_obj_t * card_create(lv_obj_t * parent, int x, int y, int w, int h);
void       card_set_points(const float * x, const float * y, int n);
void       card_set_range(float stroke_max, float load_max);

#ifdef __cplusplus
} /*extern "C"*/
#endif

#endif
