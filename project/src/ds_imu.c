/**
 * @file    ds_imu.c
 * @brief   MPU6050/6500 倾角数据源（对应文档第 8 节）
 *
 * 位移来自真实 IMU；载荷暂时仍用参数方程合成，
 * 等 TLB4 Modbus 接上后替换 ds_load 部分。
 */
#define _GNU_SOURCE
#include "../include/datasource.h"
#include "../include/config.h"

#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include <errno.h>
#include <math.h>
#include <time.h>
#include <sys/ioctl.h>
#include <linux/i2c-dev.h>
#include <linux/i2c.h>

#define REG_SMPLRT   0x19
#define REG_CONFIG   0x1A
#define REG_GYRO_CFG 0x1B
#define REG_ACC_CFG  0x1C
#define REG_ACC_XH   0x3B
#define REG_PWR1     0x6B
#define REG_WHOAMI   0x75

static int    g_fd = -1;
static float  g_bias_gx = 0.0f;
static double g_theta = 0.0;      /* 互补滤波后的倾角，度 */
static float  g_theta0 = 0.0f;    /* ← 新增：开机零位角 */
static int    g_inited = 0;

#define PI 3.14159265358979323846

static int i2c_wr(uint8_t reg, uint8_t val)
{
    uint8_t buf[2] = { reg, val };
    return (write(g_fd, buf, 2) == 2) ? 0 : -1;
}

static int i2c_rd(uint8_t reg, uint8_t *buf, int len)
{
    struct i2c_msg msgs[2];
    struct i2c_rdwr_ioctl_data pack;

    msgs[0].addr = IMU_ADDR; msgs[0].flags = 0;
    msgs[0].len  = 1;        msgs[0].buf   = &reg;

    msgs[1].addr = IMU_ADDR; msgs[1].flags = I2C_M_RD;
    msgs[1].len  = len;      msgs[1].buf   = buf;

    pack.msgs = msgs; pack.nmsgs = 2;
    return (ioctl(g_fd, I2C_RDWR, &pack) < 0) ? -1 : 0;
}

int ds_init(void)
{
    uint8_t id = 0;
    int i, n = 200;
    float sum = 0.0f;
    uint8_t b[14];

    g_fd = open(IMU_I2C_DEV, O_RDWR);
    if (g_fd < 0) { perror(IMU_I2C_DEV); return -1; }
    if (ioctl(g_fd, I2C_SLAVE, IMU_ADDR) < 0)
    { perror("I2C_SLAVE"); close(g_fd); g_fd = -1; return -1; }

    if (i2c_rd(REG_WHOAMI, &id, 1) != 0 || (id != 0x68 && id != 0x70 && id != 0x71))
    {
        printf("[imu] WHO_AM_I=0x%02X, 设备异常\n", id);
        return -1;
    }
    printf("[imu] WHO_AM_I=0x%02X\n", id);

    /* 复位 -> 唤醒（0x01 用 PLL，这一步很关键） */
    i2c_wr(REG_PWR1, 0x80); usleep(100000);
    i2c_wr(REG_PWR1, 0x01); usleep(50000);

    i2c_wr(REG_CONFIG,   0x03);   /* DLPF 44Hz */
    i2c_wr(REG_GYRO_CFG, 0x00);   /* ±250 °/s -> 131 LSB/dps */
    i2c_wr(REG_ACC_CFG,  0x00);   /* ±2 g      -> 16384 LSB/g */
    i2c_wr(REG_SMPLRT,   0x09);   /* 100 Hz */

    /* 静止标定陀螺零偏 */
    usleep(200000);
    for (i = 0; i < n; i++)
    {
        if (0 == i2c_rd(REG_ACC_XH, b, 14))
            sum += (int16_t)((b[8] << 8) | b[9]);   /* GYRO_X */
        usleep(2000);
    }
    g_bias_gx = sum / n;

    printf("[imu] 陀螺零偏 = %.1f LSB (%.2f °/s)\n",
           g_bias_gx, g_bias_gx / 131.0f);

        /* 开机零位：静止取 100 次加速度角度的平均 */
    {
        float acc_sum = 0.0f;
        int   acc_cnt = 0;
        int   k;

        for (k = 0; k < 100; k++)
        {
            if (0 == i2c_rd(REG_ACC_XH, b, 14))
            {
                float ax = (int16_t)((b[0] << 8) | b[1]) / 16384.0f;
                float az = (int16_t)((b[4] << 8) | b[5]) / 16384.0f;

                acc_sum += atan2f(ax, az) * (float)(180.0 / PI);
                acc_cnt++;
            }
            usleep(5000);
        }

        g_theta0 = (acc_cnt > 0) ? (acc_sum / acc_cnt) : 0.0f;
        g_theta  = g_theta0;

        printf("[imu] 零位角 = %.2f°\n", g_theta0);
    }

    g_inited = 1;
    return 0;
}

int ds_read(struct msgdata *out)
{
    struct timespec ts   = { 0, IMU_SAMPLE_MS * 1000000L };
    static struct timespec last = { 0, 0 };
    struct timespec now;
    uint8_t b[14];
    int16_t ax, ay, az, gx;
    float   axg, ayg, azg, rate, acc_ang, dt;

    if (!g_inited || !out) return -1;

    nanosleep(&ts, NULL);                    /* ← 关键：控制采样节奏 */

    clock_gettime(CLOCK_MONOTONIC, &now);
    if (last.tv_sec == 0)
        dt = IMU_SAMPLE_MS / 1000.0f;
    else
    {
        dt = (float)(now.tv_sec - last.tv_sec)
           + (float)(now.tv_nsec - last.tv_nsec) / 1e9f;
        if (dt <= 0.0f || dt > 1.0f) dt = IMU_SAMPLE_MS / 1000.0f;
    }
    last = now;

    if (i2c_rd(REG_ACC_XH, b, 14) != 0) return -1;

    ax = (int16_t)((b[0] << 8) | b[1]);
    ay = (int16_t)((b[2] << 8) | b[3]);
    az = (int16_t)((b[4] << 8) | b[5]);
    gx = (int16_t)((b[8] << 8) | b[9]);

    axg = ax / 16384.0f;
    ayg = ay / 16384.0f;
    azg = az / 16384.0f;

    /* 绕 Y 轴倾角 */
    acc_ang = atan2f(axg, azg) * (float)(180.0 / PI);

    rate = (gx - g_bias_gx) / 131.0f;        /* °/s */

    g_theta = IMU_ALPHA * (g_theta + rate * dt)
            + (1.0f - IMU_ALPHA) * acc_ang;

    /* 角度 -> 位移 */
    out->stroke = (float)((g_theta - g_theta0) * IMU_R);
    if (out->stroke < 0.0f)    out->stroke = 0.0f;
    if (out->stroke > 5.0f)    out->stroke = 5.0f;

    out->pressure = 60.0f + 20.0f * sinf((float)g_theta * (float)(PI / 180.0));

            static int dbg = 0;
        if ((dbg++ % 20) == 0)
            printf("[imu] ax=%.3f az=%.3f gx=%.1f acc=%.2f th=%.2f s=%.3f\n",
                   axg, azg, rate, acc_ang, g_theta, out->stroke);

    return 1;
}

void ds_deinit(void)
{
    if (g_fd >= 0)
    {
        close(g_fd);
        g_fd = -1;
    }
    g_inited = 0;
}