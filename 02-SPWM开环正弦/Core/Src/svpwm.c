#include "svpwm.h"
#include <math.h>

/**
 * @file    svpwm.c
 * @brief   正弦调制 + 零序注入（等效 SVPWM）
 *
 * 原理：
 *   1. 先算三相"纯交流"分量（以 0 为中心，幅值 0.5·m）：
 *        va = 0.5·m·cos(θ)
 *        vb = 0.5·m·cos(θ - 120°)
 *        vc = 0.5·m·cos(θ + 120°)
 *   2. 减去三相中的 (max + min) / 2 —— 这就是零序注入。
 *      它不改变线电压（相间电压），但把三相整体"往中间压"，
 *      相当于把正弦波的顶部削平，从而多榨出 15% 的母线利用率。
 *   3. 最后加上 0.5 的直流偏置，变成占空比：
 *        duty = 0.5 + (v - offset)
 *
 * ⚠ 常见的写法错误：如果先算 da = 0.5 + 0.5·m·cos(θ)，
 *   再减 offset = 0.5·(dmax + dmin)，结果会以 0 为中心而不是 0.5，
 *   低频小 m 时直接变成负数，被 clamp 到 0，三相输出全废。
 *   正确顺序是：先减零序、再加偏置。
 *
 * 相比教科书上的"判断扇区 → 算 T1/T2/T0"，这个写法没有分支、没有查表，
 * 更适合放在中断里跑。
 *
 * 调制比 m 的含义：
 *   m = 1.0  -> 相电压峰值 = 0.5·Vbus（与普通正弦 PWM 的线性极限相同）
 *   m = 1.15 -> 相电压峰值 = 0.577·Vbus（SVPWM 的极限，再大就过调制削顶）
 *   本工程把上限压到 0.95，留足余量。
 */

#define TWO_PI      6.28318530718f
#define SIN_120     0.86602540378f   /* sin(120°) */
#define COS_120     (-0.5f)          /* cos(120°) */

void svpwm_from_angle(float theta, float m, float duty[3])
{
    float sa, ca, cb, cc;
    float va, vb, vc;
    float vmax, vmin, offset;

    /* 角度归一化到 [0, 2π)，避免长时间累加后精度丢失 */
    while (theta >= TWO_PI) theta -= TWO_PI;
    while (theta < 0.0f)    theta += TWO_PI;

    if (m < 0.0f) m = 0.0f;
    if (m > 1.0f) m = 1.0f;

    sa = sinf(theta);
    ca = cosf(theta);

    /* 用旋转公式推出另外两相，省掉两次三角函数调用 */
    cb = COS_120 * ca + SIN_120 * sa;   /* cos(θ - 120°) */
    cc = COS_120 * ca - SIN_120 * sa;   /* cos(θ + 120°) */

    /* 交流分量，以 0 为中心 */
    va = 0.5f * m * ca;
    vb = 0.5f * m * cb;
    vc = 0.5f * m * cc;

    /* 零序注入：减去 (max + min) / 2 */
    vmax = va; if (vb > vmax) vmax = vb; if (vc > vmax) vmax = vc;
    vmin = va; if (vb < vmin) vmin = vb; if (vc < vmin) vmin = vc;
    offset = 0.5f * (vmax + vmin);

    /* 加 0.5 直流偏置得到占空比，结果恒在 [0, 1] 内（m ≤ 1 时） */
    duty[0] = 0.5f + (va - offset);
    duty[1] = 0.5f + (vb - offset);
    duty[2] = 0.5f + (vc - offset);
}
