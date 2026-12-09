#ifndef __VF_H__
#define __VF_H__

#include "main.h"

/**
 * @file    vf.h
 * @brief   开环 V/F 控制：给定频率 → 按恒压频比给电压 → 强拖电机转
 *
 * 对应 B 站《从1开始学习FOC》第4章（VF 模式）。
 * 这里没有任何反馈：没有电流环、没有编码器，频率完全靠软件"猜"。
 * 它的作用是把"三相正弦"和"能转起来"这两件事先验证掉。
 *
 * 节拍：TIM6 10 kHz 中断，每 100 µs 做一次
 *   频率斜坡 → 角度累加 → V/F 曲线 → spwm 算占空比 → 写 CCR
 */

/* ---------------- 节拍 ---------------- */
#define VF_TICK_HZ          10000.0f
#define VF_TS               (1.0f / VF_TICK_HZ)      /* 100 us */

/* ---------------- V/F 曲线（第一次上电主要调这几个） ----------------
 * 按 2804 云台电机标定：7 极对、220 KV、12 V 下 2700 rpm
 *   电频率 = 2700 * 7 / 60 = 315 Hz，额定点线电压 12 V
 *   24 V 母线时 12 V 线电压对应 m ≈ 0.82，额定点取 0.85 留余量
 *   斜率 0.0025 /Hz：50 Hz→2.7 V，100 Hz→4.6 V，315 Hz→12.5 V（线电压有效值）
 * 换电机必须重算这三个数，否则低频过励会把绕组烧了。
 */
#define VF_BOOST            0.06f    /* 0 Hz 时的调制比：补 I*R 压降，约 0.19 A（每相 2.75R） */
#define VF_F_NOMINAL        315.0f   /* 额定电频率（Hz），V/f 曲线拐点 = 2700 rpm 机械转速 */
#define VF_M_NOMINAL        0.85f    /* 额定点调制比（12 V 线电压 @ 24 V 母线） */
#define VF_SLOPE            ((VF_M_NOMINAL - VF_BOOST) / VF_F_NOMINAL)
#define VF_M_MAX            0.95f    /* 调制比上限，留 5% 余量 */

/* ---------------- 运行范围 ---------------- */
#define VF_F_MAX            100.0f   /* 电频率上限（Hz） */
#define VF_F_START          10.0f    /* 上电默认目标频率（Hz） */
#define VF_RAMP_HZ_PER_S    10.0f    /* 频率爬坡速度：从 0 到 50 Hz 要 5 秒 */

/* ---------------- 母线 ---------------- */
#define VF_VDC_NOMINAL      24.0f    /* 标称母线电压（V），用于电压→占空比换算 */

/** @brief 初始化 TIM6（10 kHz 控制节拍）与默认参数，不启动输出 */
void vf_init(void);

/** @brief 启动：三相先给 50% → 切互补 PWM → 置 MOE → 开中断 */
void vf_start(void);

/** @brief 停止：关中断、清 MOE，三相停止斩波 */
void vf_stop(void);

/** @brief TIM6 中断入口里调用（判标志 + 清标志 + 跑一拍） */
void vf_irq_handler(void);

/** @brief 控制节拍本体，正常只由 vf_irq_handler 调用 */
void vf_tick(void);

/** @brief 设置目标电频率（Hz），内部有斜坡，不会突变 */
void vf_set_target_hz(float hz);

/** @brief 设置方向：+1 正转，-1 反转 */
void vf_set_dir(int8_t dir);

/** @brief 读当前目标频率（Hz） */
float vf_get_target_hz(void);

/** @brief 读当前实际频率（Hz，爬坡中） */
float vf_get_hz(void);

/** @brief 读当前调制比（0~1），调试与显示用 */
float vf_get_modulation(void);

/** @brief 1 = 正在输出 */
uint8_t vf_is_running(void);

#endif // __VF_H__
