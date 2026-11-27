// 由 SquareLine Studio 1.5.3 工程改造而来（LVGL 8.3.11）
// SCREEN: ui_Screen1 —— 抽油机监控主界面 800x480

#ifndef UI_SCREEN1_H
#define UI_SCREEN1_H

#ifdef __cplusplus
extern "C" {
#endif

// SCREEN: ui_Screen1
extern void ui_Screen1_screen_init(void);
extern void ui_Screen1_screen_destroy(void);
extern lv_obj_t * ui_Screen1;

// 顶栏
extern lv_obj_t * ui_TopBar;
extern lv_obj_t * ui_TitleLabel;
extern lv_obj_t * ui_TimeLabel;
extern lv_obj_t * ui_RunPill;
extern lv_obj_t * ui_RunLabel;
extern lv_obj_t * ui_NetPill;
extern lv_obj_t * ui_NetLabel;

// 示功图卡片
extern lv_obj_t * ui_CardPanel;
extern lv_obj_t * ui_CardTitle;
extern lv_obj_t * ui_CardSub;

// 右侧参数栏
extern lv_obj_t * ui_InfoPanel;
extern lv_obj_t * ui_PressLabel;
extern lv_obj_t * ui_PressValue;
extern lv_obj_t * ui_StrokeLabel;
extern lv_obj_t * ui_StrokeValue;
extern lv_obj_t * ui_AreaLabel;
extern lv_obj_t * ui_AreaValue;
extern lv_obj_t * ui_FreqLabel;
extern lv_obj_t * ui_FreqValue;

// 底部按钮
extern lv_obj_t * ui_BtnStart;
extern lv_obj_t * ui_BtnStop;
extern lv_obj_t * ui_BtnDown;
extern lv_obj_t * ui_BtnUp;

// CUSTOM VARIABLES

#ifdef __cplusplus
} /*extern "C"*/
#endif

#endif
