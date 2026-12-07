#ifndef __SIXSTEP_H__
#define __SIXSTEP_H__

#include "main.h"

/**
 * @file    sixstep.h
 * @brief   六步换相（方波驱动）状态机
 *
 * 只负责"什么时候开哪两个管子"，不碰寄存器细节，也不管电流和角度。
 * 开环强拖：换相周期由 sixstep_set_period_us() 直接给定，不看过零点。
 */

/** @brief 初始化换相定时器（TIM7，10 kHz）与默认参数 */
void sixstep_init(void);

/** @brief 设置上桥 PWM 占空比，0.0 ~ 1.0 */
void sixstep_set_duty(float duty);

/** @brief 设置换相周期（微秒），越小转得越快 */
void sixstep_set_period_us(uint32_t us);

/** @brief 读回实际换相周期（微秒）。注意被量化到 100 µs 的整数倍 */
uint32_t sixstep_get_period_us(void);

/** @brief 设置方向：+1 正转，-1 反转 */
void sixstep_set_dir(int8_t dir);

/** @brief 启动：先落到第 0 步，再开输出和换相定时器 */
void sixstep_start(void);

/** @brief 停止：关换相定时器并关闭所有输出 */
void sixstep_stop(void);

/** @brief 当前处于第几步（0~5），调试用 */
uint8_t sixstep_get_step(void);

#endif // __SIXSTEP_H__
