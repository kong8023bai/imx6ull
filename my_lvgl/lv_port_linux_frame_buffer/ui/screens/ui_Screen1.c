// 由 SquareLine Studio 1.5.3 工程改造而来（LVGL 8.3.11）
// SCREEN: ui_Screen1 —— 抽油机监控主界面
//
// 设计分辨率 800x480。所有坐标都由 SCR_W / SCR_H 推导，
// 换成 1024x600 只需要改这两个宏。

#include "../ui.h"
#include "../card_widget.h"

#include <stdio.h>

#define SCR_W 800
#define SCR_H 480

// ---------------- 配色 ----------------
#define C_BG1     0x0A0E13
#define C_BG2     0x161E28
#define C_CARD    0x151C25
#define C_TILE    0x1B2330
#define C_LINE    0x232D3A
#define C_TXT     0xEAF2F8
#define C_DIM     0x7D8B9A
#define C_GRN     0x21D4A4
#define C_RED     0xFF6B6B
#define C_ORG     0xFFA94D
#define C_BTN     0x1E2833

// ---------------- 字体 ----------------
// Font2: 17px 4bpp，含完整中文与 ASCII，用于所有文字
// Font1: 18px 1bpp，纯 ASCII，留给示功图刻度用
#define F_CN      (&ui_font_Font2)
#define F_NUM     (&ui_font_Font2)

// ---------------- 控件 ----------------
lv_obj_t * ui_Screen1 = NULL;

lv_obj_t * ui_TopBar = NULL;
lv_obj_t * ui_TitleLabel = NULL;
lv_obj_t * ui_TimeLabel = NULL;
lv_obj_t * ui_RunPill = NULL;
lv_obj_t * ui_RunLabel = NULL;
lv_obj_t * ui_NetPill = NULL;
lv_obj_t * ui_NetLabel = NULL;

lv_obj_t * ui_CardPanel = NULL;
lv_obj_t * ui_CardTitle = NULL;
lv_obj_t * ui_CardSub = NULL;

lv_obj_t * ui_InfoPanel = NULL;
lv_obj_t * ui_PressLabel = NULL;
lv_obj_t * ui_PressValue = NULL;
lv_obj_t * ui_StrokeLabel = NULL;
lv_obj_t * ui_StrokeValue = NULL;
lv_obj_t * ui_AreaLabel = NULL;
lv_obj_t * ui_AreaValue = NULL;
lv_obj_t * ui_FreqLabel = NULL;
lv_obj_t * ui_FreqValue = NULL;

lv_obj_t * ui_BtnStart = NULL;
lv_obj_t * ui_BtnStop = NULL;
lv_obj_t * ui_BtnDown = NULL;
lv_obj_t * ui_BtnUp = NULL;

// ---------------- 内部状态 ----------------
static ui_btn_cb_t s_btn_cb = NULL;
static int          s_run = -1;
static int          s_net = -1;

// =========================================================
//  基础件
// =========================================================

static lv_obj_t * mk_box(lv_obj_t * parent, int x, int y, int w, int h,
                         uint32_t color, int radius, int border)
{
    lv_obj_t * o = lv_obj_create(parent);

    lv_obj_remove_style_all(o);
    lv_obj_set_pos(o, x, y);
    lv_obj_set_size(o, w, h);
    lv_obj_set_style_bg_color(o, lv_color_hex(color), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(o, LV_OPA_COVER, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_radius(o, radius, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_all(o, 0, LV_PART_MAIN | LV_STATE_DEFAULT);

    if (border)
    {
        lv_obj_set_style_border_width(o, 1, LV_PART_MAIN | LV_STATE_DEFAULT);
        lv_obj_set_style_border_color(o, lv_color_hex(C_LINE), LV_PART_MAIN | LV_STATE_DEFAULT);
    }
    else
    {
        lv_obj_set_style_border_width(o, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    }

    return o;
}

static lv_obj_t * mk_label(lv_obj_t * parent, int x, int y, int w, int h,
                           const lv_font_t * font, uint32_t color,
                           lv_text_align_t align, const char * txt)
{
    lv_obj_t * l = lv_label_create(parent);

    lv_obj_set_pos(l, x, y);
    lv_obj_set_size(l, w, h);
    lv_obj_set_style_text_font(l, font, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(l, lv_color_hex(color), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_align(l, align, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_all(l, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_label_set_long_mode(l, LV_LABEL_LONG_CLIP);
    lv_label_set_text(l, txt);

    return l;
}

static lv_obj_t * mk_pill(lv_obj_t * parent, int x, int y, int w, int h,
                          uint32_t color, lv_obj_t ** out_label, const char * txt)
{
    lv_obj_t * p = lv_obj_create(parent);

    lv_obj_remove_style_all(p);
    lv_obj_set_pos(p, x, y);
    lv_obj_set_size(p, w, h);
    lv_obj_set_style_bg_color(p, lv_color_hex(color), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(p, LV_OPA_20, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_radius(p, h / 2, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(p, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_all(p, 0, LV_PART_MAIN | LV_STATE_DEFAULT);

    *out_label = mk_label(p, 0, (h - 17) / 2, w, 18, F_CN, color,
                          LV_TEXT_ALIGN_CENTER, txt);
    return p;
}

static void btn_evt(lv_event_t * e)
{
    if (s_btn_cb)
        s_btn_cb((int)(lv_uintptr_t)lv_event_get_user_data(e));
}

static lv_obj_t * mk_btn(lv_obj_t * parent, int x, int y, int w, int h,
                         uint32_t color, const char * txt, int id)
{
    lv_obj_t * b = lv_btn_create(parent);
    lv_obj_t * l;

    lv_obj_set_pos(b, x, y);
    lv_obj_set_size(b, w, h);
    lv_obj_set_style_radius(b, h / 2, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(b, lv_color_hex(color), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(b, LV_OPA_COVER, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(b, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_width(b, 0, LV_PART_MAIN | LV_STATE_DEFAULT);

    lv_obj_set_style_bg_color(b, lv_color_darken(lv_color_hex(color), LV_OPA_20),
                              LV_PART_MAIN | LV_STATE_PRESSED);

    l = lv_label_create(b);
    lv_label_set_text(l, txt);
    lv_obj_set_style_text_font(l, F_CN, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(l, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_center(l);

    lv_obj_add_event_cb(b, btn_evt, LV_EVENT_CLICKED, (void *)(lv_uintptr_t)id);
    return b;
}

// 参数行：左侧中文标题，右侧数值 + 单位
static void mk_row(lv_obj_t * parent, int y, int rowH, int w,
                   const char * title, const char * unit,
                   lv_obj_t ** out_label, lv_obj_t ** out_value)
{
    *out_label = mk_label(parent, 24, y + (rowH - 17) / 2, 100, 20,
                          F_CN, C_DIM, LV_TEXT_ALIGN_LEFT, title);

    *out_value = mk_label(parent, 96, y + (rowH - 17) / 2, w - 96 - 64, 20,
                          F_NUM, C_TXT, LV_TEXT_ALIGN_RIGHT, "0");

    mk_label(parent, w - 56, y + (rowH - 17) / 2, 40, 20,
             F_CN, C_DIM, LV_TEXT_ALIGN_RIGHT, unit);
}

// =========================================================
//  屏幕构建
// =========================================================

void ui_Screen1_screen_init(void)
{
    const int M        = 16;                       // 外边距
    const int TOP_H    = 48;                       // 顶栏高
    const int GAP      = 12;
    const int BTN_H    = 52;
    const int contentY = TOP_H + GAP;
    const int contentH = SCR_H - contentY - BTN_H - GAP * 2;
    const int leftW    = (SCR_W - 3 * M) * 62 / 100;
    const int rightX   = M + leftW + GAP;
    const int rightW   = SCR_W - M - rightX;
    const int rowH     = contentH / 4;
    const int btnY     = contentY + contentH + GAP;
    const int btnW     = (SCR_W - 2 * M - 3 * GAP) / 4;
    int i;

    ui_Screen1 = lv_obj_create(NULL);
    lv_obj_clear_flag(ui_Screen1, LV_OBJ_FLAG_SCROLLABLE);

    lv_obj_set_style_bg_color(ui_Screen1, lv_color_hex(C_BG1), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_grad_color(ui_Screen1, lv_color_hex(C_BG2), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_grad_dir(ui_Screen1, LV_GRAD_DIR_VER, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_Screen1, LV_OPA_COVER, LV_PART_MAIN | LV_STATE_DEFAULT);

    // ---------------- 顶栏 ----------------
    ui_TopBar = mk_box(ui_Screen1, 0, TOP_H - 1, SCR_W, 1, C_LINE, 0, 0);

    mk_box(ui_Screen1, 20, (TOP_H - 8) / 2, 8, 8, C_GRN, LV_RADIUS_CIRCLE, 0);

    ui_TitleLabel = mk_label(ui_Screen1, 38, (TOP_H - 17) / 2, 220, 20,
                             F_CN, C_TXT, LV_TEXT_ALIGN_LEFT, "抽油机智能监控");

    ui_TimeLabel = mk_label(ui_Screen1, SCR_W - 330, (TOP_H - 17) / 2, 110, 20,
                            F_CN, C_DIM, LV_TEXT_ALIGN_RIGHT, "--:--:--");

    ui_RunPill = mk_pill(ui_Screen1, SCR_W - 210, (TOP_H - 24) / 2, 84, 24,
                         C_GRN, &ui_RunLabel, "运行");
    ui_NetPill = mk_pill(ui_Screen1, SCR_W - 118, (TOP_H - 24) / 2, 98, 24,
                         C_GRN, &ui_NetLabel, "在线");

    // ---------------- 示功图卡片 ----------------
    ui_CardPanel = mk_box(ui_Screen1, M, contentY, leftW, contentH, C_CARD, 12, 1);

    ui_CardTitle = mk_label(ui_CardPanel, 20, 16, 120, 20,
                            F_CN, C_TXT, LV_TEXT_ALIGN_LEFT, "示功图");
    ui_CardSub = mk_label(ui_CardPanel, leftW - 190, 16, 170, 20,
                          F_CN, C_DIM, LV_TEXT_ALIGN_RIGHT, "压力-冲程");

    card_create(ui_CardPanel, 16, 46, leftW - 32, contentH - 62);

    // ---------------- 右侧参数栏 ----------------
    ui_InfoPanel = mk_box(ui_Screen1, rightX, contentY, rightW, contentH, C_CARD, 12, 1);

    mk_row(ui_InfoPanel, 0 * rowH, rowH, rightW, "压力", "kN",
           &ui_PressLabel, &ui_PressValue);
    mk_row(ui_InfoPanel, 1 * rowH, rowH, rightW, "冲程", "m",
           &ui_StrokeLabel, &ui_StrokeValue);
    mk_row(ui_InfoPanel, 2 * rowH, rowH, rightW, "面积", "kNm",
           &ui_AreaLabel, &ui_AreaValue);
    mk_row(ui_InfoPanel, 3 * rowH, rowH, rightW, "频率", "Hz",
           &ui_FreqLabel, &ui_FreqValue);

    for (i = 1; i < 4; i++)
        mk_box(ui_InfoPanel, 24, i * rowH, rightW - 48, 1, C_LINE, 0, 0);

    // ---------------- 底部按钮 ----------------
    ui_BtnStart = mk_btn(ui_Screen1, M, btnY, btnW, BTN_H, C_GRN, "启动", UI_BTN_START);
    ui_BtnStop  = mk_btn(ui_Screen1, M + (btnW + GAP) * 1, btnY, btnW, BTN_H, C_RED, "停机", UI_BTN_STOP);
    ui_BtnDown  = mk_btn(ui_Screen1, M + (btnW + GAP) * 2, btnY, btnW, BTN_H, C_BTN, "频率-", UI_BTN_DOWN);
    ui_BtnUp    = mk_btn(ui_Screen1, M + (btnW + GAP) * 3, btnY, btnW, BTN_H, C_BTN, "频率+", UI_BTN_UP);
}

void ui_Screen1_screen_destroy(void)
{
    if (ui_Screen1) lv_obj_del(ui_Screen1);

    ui_Screen1 = NULL;
    ui_TopBar = NULL;
    ui_TitleLabel = NULL;
    ui_TimeLabel = NULL;
    ui_RunPill = NULL;
    ui_RunLabel = NULL;
    ui_NetPill = NULL;
    ui_NetLabel = NULL;
    ui_CardPanel = NULL;
    ui_CardTitle = NULL;
    ui_CardSub = NULL;
    ui_InfoPanel = NULL;
    ui_PressLabel = NULL;
    ui_PressValue = NULL;
    ui_StrokeLabel = NULL;
    ui_StrokeValue = NULL;
    ui_AreaLabel = NULL;
    ui_AreaValue = NULL;
    ui_FreqLabel = NULL;
    ui_FreqValue = NULL;
    ui_BtnStart = NULL;
    ui_BtnStop = NULL;
    ui_BtnDown = NULL;
    ui_BtnUp = NULL;
}

// =========================================================
//  业务接口
// =========================================================

void ui_set_button_cb(ui_btn_cb_t cb)
{
    s_btn_cb = cb;
}

void ui_set_values(float pressure, float stroke, float area, float freq)
{
    char b[24];

    if (ui_PressValue)
    {
        snprintf(b, sizeof(b), "%.2f", pressure);
        lv_label_set_text(ui_PressValue, b);
    }
    if (ui_StrokeValue)
    {
        snprintf(b, sizeof(b), "%.3f", stroke);
        lv_label_set_text(ui_StrokeValue, b);
    }
    if (ui_AreaValue)
    {
        snprintf(b, sizeof(b), "%.2f", area);
        lv_label_set_text(ui_AreaValue, b);
    }
    if (ui_FreqValue)
    {
        snprintf(b, sizeof(b), "%.1f", freq);
        lv_label_set_text(ui_FreqValue, b);
    }
}

void ui_set_run(int running)
{
    if (running == s_run || !ui_RunLabel) return;
    s_run = running;

    lv_label_set_text(ui_RunLabel, running ? "运行" : "停机");
    lv_obj_set_style_text_color(ui_RunLabel,
        lv_color_hex(running ? C_GRN : C_RED), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(ui_RunPill,
        lv_color_hex(running ? C_GRN : C_RED), LV_PART_MAIN | LV_STATE_DEFAULT);
}

void ui_set_net(int online)
{
    if (online == s_net || !ui_NetLabel) return;
    s_net = online;

    lv_label_set_text(ui_NetLabel, online ? "在线" : "离线");
    lv_obj_set_style_text_color(ui_NetLabel,
        lv_color_hex(online ? C_GRN : C_DIM), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(ui_NetPill,
        lv_color_hex(online ? C_GRN : C_DIM), LV_PART_MAIN | LV_STATE_DEFAULT);
}

void ui_update_card(const float * x, const float * y, int n)
{
    card_set_points(x, y, n);
}
