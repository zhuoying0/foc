#ifndef __BSP_MOTOR_PWM_H__
#define __BSP_MOTOR_PWM_H__

#include "main.h"

/**
 * @file    bsp_motor_pwm.h
 * @brief   电机 PWM 端口层：TIM1 三相互补（只负责"把占空比变成波形"）
 *
 * 硬件连接（foc双驱板 U3）：
 *   PA8  -> TIM1_CH1   (M0 上桥 A)      PB13 -> TIM1_CH1N (M0 下桥 A)
 *   PA9  -> TIM1_CH2   (M0 上桥 B)      PB14 -> TIM1_CH2N (M0 下桥 B)
 *   PA10 -> TIM1_CH3   (M0 上桥 C)      PB15 -> TIM1_CH3N (M0 下桥 C)
 *
 * 本文件不含任何电机知识：不知道换相、不知道角度、不知道电流。
 */

typedef enum {
    PHASE_A = 0,
    PHASE_B = 1,
    PHASE_C = 2
} phase_t;

typedef enum {
    PHASE_OUT_FLOAT = 0,  // 上下管都关（该相悬空）
    PHASE_OUT_PWM_HIGH,   // 上桥按占空比斩波，下桥常关
    PHASE_OUT_LOW_ON      // 上桥常关，下桥常通
} phase_out_t;

/** @brief 初始化 TIM1 为 20 kHz 中心对齐、三相互补、死区约 1 us */
void bsp_motor_pwm_init(void);

/** @brief 设置某相占空比，duty 取值 0.0 ~ 1.0（只对 PHASE_OUT_PWM_HIGH 有效） */
void bsp_motor_pwm_set_duty(phase_t ph, float duty);

/** @brief 设置某相输出状态（悬空 / 上桥斩波 / 下桥常通） */
void bsp_motor_pwm_set_output(phase_t ph, phase_out_t mode);

/** @brief 允许输出（置 MOE），调用前必须已完成 drv8303_enable() */
void bsp_motor_pwm_enable(void);

/** @brief 立即关闭输出（清 MOE），三相全部悬空 */
void bsp_motor_pwm_disable(void);

/** @brief 读取 ARR，SVPWM 计算时要用 */
uint32_t bsp_motor_pwm_get_arr(void);

#endif // __BSP_MOTOR_PWM_H__
