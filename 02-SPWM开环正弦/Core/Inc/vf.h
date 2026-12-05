#ifndef __VF_H__
#define __VF_H__

#include "main.h"

/**
 * @file    vf.h
 * @brief   开环 V/F 控制：给定频率，按恒压频比输出电压，强拖电机旋转
 *
 * 这是从"方波"走向"正弦"的第一步：三相输出真正的正弦波，
 * 但没有电流环、没有角度反馈，频率完全靠软件"猜"。
 */

#define VF_F_MAX        100.0f   /* 电频率上限（Hz） */
#define VF_F_START      10.0f    /* 上电默认目标频率（Hz） */

/** @brief 初始化 TIM6（10 kHz 控制节拍）与默认参数 */
void vf_init(void);

/** @brief 启动：三相进入互补 PWM，从 0 Hz 开始爬坡 */
void vf_start(void);

/** @brief 停止：关定时器并关闭所有输出 */
void vf_stop(void);

/** @brief 设置目标电频率（Hz），内部有斜坡，不会突变 */
void vf_set_target_hz(float hz);

/** @brief 设置方向：+1 正转，-1 反转 */
void vf_set_dir(int8_t dir);

/** @brief 读当前目标频率（Hz） */
float vf_get_target_hz(void);

/** @brief 读当前实际频率（Hz，爬坡中） */
float vf_get_hz(void);

/** @brief 读当前调制比（0~1），调试观察用 */
float vf_get_modulation(void);

#endif // __VF_H__
