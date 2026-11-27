// 由 SquareLine Studio 1.5.3 工程改造而来（LVGL 8.3.11）
// 结构、命名、初始化流程与原导出保持一致，仅替换屏幕内容。
// Project name: SquareLine_Project

#ifndef _SQUARELINE_PROJECT_UI_H
#define _SQUARELINE_PROJECT_UI_H

#ifdef __cplusplus
extern "C" {
#endif

#include "lvgl/lvgl.h"

#include "ui_helpers.h"
#include "ui_events.h"


///////////////////// SCREENS ////////////////////

#include "screens/ui_Screen1.h"

///////////////////// VARIABLES ////////////////////


// EVENTS

extern lv_obj_t * ui____initial_actions0;

// FONTS
LV_FONT_DECLARE(ui_font_Font1);
LV_FONT_DECLARE(ui_font_Font2);

// UI INIT
void ui_init(void);
void ui_destroy(void);

///////////////////// 业务接口 ////////////////////
// 由显示线程调用；LVGL 非线程安全，不要在其他线程里调这些函数。

// 底部按钮 id
enum {
    UI_BTN_START = 0,
    UI_BTN_STOP,
    UI_BTN_DOWN,
    UI_BTN_UP
};

typedef void (*ui_btn_cb_t)(int id);

void ui_set_button_cb(ui_btn_cb_t cb);

void ui_set_values(float pressure, float stroke, float area, float freq);
void ui_set_run(int running);
void ui_set_net(int online);
void ui_update_card(const float *x, const float *y, int n);

#ifdef __cplusplus
} /*extern "C"*/
#endif

#endif
