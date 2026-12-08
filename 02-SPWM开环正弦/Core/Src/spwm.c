#include "spwm.h"
#include <math.h>

/**
 * @file    spwm.c
 * @brief   反 Park + 反 Clarke + 占空比映射
 *
 * 链路（B 站《从1开始学习FOC》第2章 → 第3章）：
 *
 *   Ud/Uq ──反Park──► Uα/Uβ ──反Clarke──► Ua/Ub/Uc ──加偏置──► duty[3]
 *
 * 反 Park（把旋转系的给定旋回静止系）：
 *   Uα = Ud·cosθ − Uq·sinθ
 *   Uβ = Ud·sinθ + Uq·cosθ
 *
 * 反 Clarke（等幅值形式，三相峰值 = 矢量幅值）：
 *   Ua = Uα
 *   Ub = −0.5·Uα + (√3/2)·Uβ
 *   Uc = −0.5·Uα − (√3/2)·Uβ
 *
 * 占空比映射：相电压是以 0 为中心的有符号量，而 CCR 只认 0~1，
 * 所以整体抬半个母线电压：
 *   duty = 0.5 + U / Vdc
 *
 * ⚠ 量纲提醒：ud/uq 是**伏特**，不是调制比。
 *   想要调制比 m 的效果，就给 ud = 0.5·m·Vdc（相电压峰值）。
 *   开环 V/F 时 uq = 0，整条链退化成 duty = 0.5 + 0.5·m·cosθ，
 *   看起来绕了一圈，但阶段 3 的电流环直接在 Ud/Uq 上做 PI，
 *   那时这套结构才是省事的关键，不要图省事跳过。
 */

#define TWO_PI        6.28318530718f
#define SQRT3_BY_2    0.86602540378f

/* 死区约占 20 kHz 周期的 2%，占空比贴到 0 或 1 时会被死区吃掉，
   留 3% 余量；上限同理，给自举电容留充电时间 */
#define DUTY_MIN      0.03f
#define DUTY_MAX      0.97f

/* -O0 下 static inline 不会真的内联，用宏避免中断里多一次函数调用 */
#define CLAMP(v, lo, hi)  ((v) < (lo) ? (lo) : (((v) > (hi)) ? (hi) : (v)))

void spwm_uvw(float ud, float uq, float theta, float vdc, float duty[3])
{
    float sa, ca;
    float u_alpha, u_beta;
    float u_a, u_b, u_c;

    /* 1. 角度归一化：theta 长时间累加后精度会掉，必须收回 [0, 2π) */
    while (theta >= TWO_PI) theta -= TWO_PI;
    while (theta < 0.0f)    theta += TWO_PI;

    /* 2. 母线电压保护：没上电时 vdc 可能为 0，别算出 inf 再灌进 CCR */
    if (vdc < 1.0f) vdc = 1.0f;

    sa = sinf(theta);
    ca = cosf(theta);

    /* 3. 反 Park：把 dq 旋到静止两相坐标 */
    u_alpha = ud * ca - uq * sa;
    u_beta  = ud * sa + uq * ca;

    /* 4. 反 Clarke：两相变三相（等幅值，系数 2/3 已归一化掉） */
    u_a = u_alpha;
    u_b = -0.5f * u_alpha + SQRT3_BY_2 * u_beta;
    u_c = -0.5f * u_alpha - SQRT3_BY_2 * u_beta;

    /* 5. 抬半个母线变成占空比，并限幅 */
    duty[0] = CLAMP(0.5f + u_a / vdc, DUTY_MIN, DUTY_MAX);
    duty[1] = CLAMP(0.5f + u_b / vdc, DUTY_MIN, DUTY_MAX);
    duty[2] = CLAMP(0.5f + u_c / vdc, DUTY_MIN, DUTY_MAX);
}
