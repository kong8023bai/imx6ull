// 示功图自绘控件（LVGL 8.3.11）
// 绘制顺序：网格 -> 坐标轴 -> 刻度 -> 半透明填充 -> 闭合曲线
//
// 填充用「逐像素列求交点 + 奇偶规则」，得到的是环形区域而不是包围盒。
// 434 列 x 113 段 ≈ 5 万次浮点运算 + 434 次 1px 竖线，
// 每个冲程周期（约 6 秒）只重绘一次，A7 上完全够用。

#include "card_widget.h"

#include <stdio.h>
#include <string.h>

LV_FONT_DECLARE(ui_font_Font2);

#define CW_MAX   256
#define PAD_L     40
#define PAD_R     12
#define PAD_T     12
#define PAD_B     28

static float     s_x[CW_MAX];
static float     s_y[CW_MAX];
static int       s_n;
static lv_obj_t * s_obj;
static float     s_xmax = 3.2f;
static float     s_ymax = 100.0f;

// 绘制回调里临时保存，供下面的绘图函数使用（单线程渲染，安全）
static lv_draw_ctx_t * g_ctx;
static int g_x0, g_x1, g_y0, g_y1;

// =========================================================
//  对外接口
// =========================================================

void card_set_range(float stroke_max, float load_max)
{
    s_xmax = (stroke_max > 0.1f) ? stroke_max : 3.2f;
    s_ymax = (load_max > 1.0f) ? load_max : 100.0f;
}

void card_set_points(const float * x, const float * y, int n)
{
    if (NULL == x || NULL == y) return;

    if (n > CW_MAX) n = CW_MAX;
    if (n < 0)      n = 0;

    memcpy(s_x, x, (size_t)n * sizeof(float));
    memcpy(s_y, y, (size_t)n * sizeof(float));
    s_n = n;

    if (s_obj) lv_obj_invalidate(s_obj);
}

// =========================================================
//  绘图小工具
// =========================================================

static void vline(int x, int y1, int y2, uint32_t c, int w, lv_opa_t opa)
{
    lv_draw_line_dsc_t d;
    lv_point_t         a;
    lv_point_t         b;

    if (y1 > y2) { int t = y1; y1 = y2; y2 = t; }

    a.x = (lv_coord_t)x;  a.y = (lv_coord_t)y1;
    b.x = (lv_coord_t)x;  b.y = (lv_coord_t)y2;

    lv_draw_line_dsc_init(&d);
    d.color = lv_color_hex(c);
    d.width = (short)w;
    d.opa   = opa;

    lv_draw_line(g_ctx, &d, &a, &b);
}

static void hline(int y, int x1, int x2, uint32_t c)
{
    lv_draw_line_dsc_t d;
    lv_point_t         a;
    lv_point_t         b;

    a.x = (lv_coord_t)x1; a.y = (lv_coord_t)y;
    b.x = (lv_coord_t)x2; b.y = (lv_coord_t)y;

    lv_draw_line_dsc_init(&d);
    d.color = lv_color_hex(c);
    d.width = 1;
    d.opa   = LV_OPA_COVER;

    lv_draw_line(g_ctx, &d, &a, &b);
}

static void seg(int x1, int y1, int x2, int y2, uint32_t c, int w)
{
    lv_draw_line_dsc_t d;
    lv_point_t         a;
    lv_point_t         b;

    a.x = (lv_coord_t)x1; a.y = (lv_coord_t)y1;
    b.x = (lv_coord_t)x2; b.y = (lv_coord_t)y2;

    lv_draw_line_dsc_init(&d);
    d.color       = lv_color_hex(c);
    d.width       = (short)w;
    d.opa         = LV_OPA_COVER;
    d.round_start = (w > 1);
    d.round_end   = (w > 1);

    lv_draw_line(g_ctx, &d, &a, &b);
}

static void tick_text(int x, int y, const char * txt)
{
    lv_draw_label_dsc_t d;
    lv_area_t           a;

    lv_draw_label_dsc_init(&d);
    d.color = lv_color_hex(0x7D8B9A);
    d.font  = &ui_font_Font2;

    a.x1 = (lv_coord_t)x;
    a.y1 = (lv_coord_t)y;
    a.x2 = (lv_coord_t)(x + 60);
    a.y2 = (lv_coord_t)(y + 20);

    lv_draw_label(g_ctx, &d, &a, txt, NULL);
}

// =========================================================
//  半透明填充（奇偶规则）
// =========================================================
static float clamp01(float v)
{
    if (v < 0.0f) return 0.0f;
    if (v > 1.0f) return 1.0f;
    return v;
}

static void fill_ring(void)
{
    const int W = g_x1 - g_x0;
    const int H = g_y1 - g_y0;
    int x, i;

    if (W <= 0 || H <= 0 || s_n < 3) return;

    for (x = g_x0; x <= g_x1; x++)
    {
        float ys[CW_MAX];
        int   ny = 0;
        float fx = (float)(x - g_x0) / (float)W;

        for (i = 0; i < s_n; i++)
        {
            int   j  = (i + 1) % s_n;
            float ax = clamp01(s_x[i] / s_xmax);
            float ay = clamp01(s_y[i] / s_ymax);
            float bx = clamp01(s_x[j] / s_xmax);
            float by = clamp01(s_y[j] / s_ymax);

            if ((ax <= fx && bx >= fx) || (bx <= fx && ax >= fx))
            {
                if (bx != ax && ny < CW_MAX)
                {
                    float t  = (fx - ax) / (bx - ax);
                    float yy = ay + t * (by - ay);

                    ys[ny++] = (float)g_y1 - yy * (float)H;
                }
            }
        }

        if (ny < 2) continue;

        for (i = 1; i < ny; i++)    // 插入排序：通常只有 2 个交点
        {
            float v = ys[i];
            int   k = i - 1;

            while (k >= 0 && ys[k] > v) { ys[k + 1] = ys[k]; k--; }
            ys[k + 1] = v;
        }

        for (i = 0; i + 1 < ny; i += 2)
            vline(x, (int)ys[i], (int)ys[i + 1], 0x21D4A4, 1, LV_OPA_20);
    }
}

// =========================================================
//  绘制回调
// =========================================================
static void draw_cb(lv_event_t * e)
{
    lv_area_t a;
    int       i;

    if (lv_event_get_code(e) != LV_EVENT_DRAW_MAIN) return;

    g_ctx = lv_event_get_draw_ctx(e);
    lv_obj_get_coords(lv_event_get_target(e), &a);

    g_x0 = a.x1 + PAD_L;
    g_x1 = a.x2 - PAD_R;
    g_y0 = a.y1 + PAD_T;
    g_y1 = a.y2 - PAD_B;

    if (g_x1 <= g_x0 || g_y1 <= g_y0) return;

    // ---------- 网格 ----------
    for (i = 1; i < 4; i++)
    {
        int x = g_x0 + (g_x1 - g_x0) * i / 4;
        int y = g_y0 + (g_y1 - g_y0) * i / 4;

        vline(x, g_y0, g_y1, 0x1C2531, 1, LV_OPA_COVER);
        hline(y, g_x0, g_x1, 0x1C2531);
    }

    // ---------- 坐标轴 ----------
    hline(g_y1, g_x0, g_x1, 0x39485A);
    vline(g_x0, g_y0, g_y1, 0x39485A, 1, LV_OPA_COVER);

    // ---------- 刻度 ----------
    {
        char b[12];

        snprintf(b, sizeof(b), "%.1f", (double)s_xmax);
        tick_text(g_x1 - 28, g_y1 + 5, b);
        tick_text(g_x0 - 10, g_y1 + 5, "0");

        snprintf(b, sizeof(b), "%.0f", (double)s_ymax);
        tick_text(g_x0 - 34, g_y0 - 8, b);
        tick_text(g_x0 - 12, g_y1 - 22, "0");
    }

    // ---------- 无数据 ----------
    if (s_n < 3)
    {
        tick_text((g_x0 + g_x1) / 2 - 26, (g_y0 + g_y1) / 2 - 9, "wait...");
        return;
    }

    // ---------- 填充 + 轮廓 ----------
    fill_ring();

    for (i = 0; i < s_n; i++)
    {
        int   j  = (i + 1) % s_n;
        float ax = clamp01(s_x[i] / s_xmax);
        float ay = clamp01(s_y[i] / s_ymax);
        float bx = clamp01(s_x[j] / s_xmax);
        float by = clamp01(s_y[j] / s_ymax);

        int x1 = g_x0 + (int)(ax * (float)(g_x1 - g_x0));
        int y1 = g_y1 - (int)(ay * (float)(g_y1 - g_y0));
        int x2 = g_x0 + (int)(bx * (float)(g_x1 - g_x0));
        int y2 = g_y1 - (int)(by * (float)(g_y1 - g_y0));

        seg(x1, y1, x2, y2, 0x21D4A4, 2);
    }
}

// =========================================================
//  创建
// =========================================================
lv_obj_t * card_create(lv_obj_t * parent, int x, int y, int w, int h)
{
    lv_obj_t * o = lv_obj_create(parent);

    lv_obj_remove_style_all(o);
    lv_obj_set_pos(o, x, y);
    lv_obj_set_size(o, w, h);
    lv_obj_set_style_bg_color(o, lv_color_hex(0x0D1319), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(o, LV_OPA_COVER, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_radius(o, 8, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(o, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_all(o, 0, LV_PART_MAIN | LV_STATE_DEFAULT);

    lv_obj_add_event_cb(o, draw_cb, LV_EVENT_DRAW_MAIN, NULL);

    s_obj = o;
    return o;
}
