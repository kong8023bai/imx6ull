#ifndef __CONFIG_H__
#define __CONFIG_H__

/* ---- 示功图模拟参数：最后接传感器时整段替换 ---- */
#define CARD_CYCLE_SEC   6.0        /* 一个冲程周期，秒 */
#define CARD_SAMPLE_MS   50         /* 采样周期 20Hz */
#define STROKE_MAX       3.0f       /* 冲程，米 */
#define LOAD_MID         60.0f      /* 平均载荷，kN */
#define LOAD_AMP         20.0f      /* 载荷振幅，kN */
#define LOAD_PHASE       0.3f       /* 相位差，让图形斜一点 */
#define LOAD_2ND         3.0f       /* 二次谐波，制造畸变 */
#define NOISE_PRESSURE   0.4f       /* 噪声，kN */
#define NOISE_STROKE     0.003f     /* 噪声，m */
#define CARD_MAX_POINTS    256      /* 一个周期最多存多少点 */
#define CARD_START_STROKE  0.05f    /* 冲程超过这个值，开始记录 */
#define CARD_END_STROKE    0.02f    /* 回落到这个值以下，一个周期结束 */
#define CARD_MIN_POINTS    20       /* 少于此点数判为无效周期 */
#define DB_PATH        "./show.db"
#define DB_KEEP_DAYS   3        /* 最多保留 3 天 */
#define DB_SAMPLE_DIV  20       /* 每 20 个采样点存 1 条 → 1Hz */
/* ---- 控制 ---- */
#define CTL_FREQ_MIN      30.0f     /* 频率下限 Hz */
#define CTL_FREQ_MAX      50.0f     /* 频率上限 Hz */
#define CTL_FREQ_STEP      1.0f     /* 每次调整步长 Hz */
#define CTL_DEADBAND       1.0f     /* 面积变化小于此值不动作，kN·m */
#define CTL_MIN_CYCLES     2        /* 至少隔几个周期才动作一次 */
#define INV_FREQ_DEFAULT  45.0f     /* 初始频率 */

/* ---- 模拟：供液变化导致示功图面积慢变 ---- */
#define MOCK_DRIFT_AMP    0.20f     /* 面积 ±20% */
#define MOCK_DRIFT_SEC    40.0f     /* 40 秒一个慢变周期 */

#define IMU_I2C_DEV     "/dev/i2c-0"
#define IMU_ADDR        0x68        /* AD0 接地；接 3.3V 用 0x69 */
#define IMU_SAMPLE_MS   50          /* 20 Hz */
#define IMU_ALPHA       0.98f       /* 互补滤波系数 */

/* 几何标定：stroke = (θ - θ0) * R */
#define IMU_R           0.10f        /* m/度，现场标定 */
#define IMU_THETA0      0.0f        /* 零位角度，静止时标定 */

#endif