#ifndef __SVPWM_H__
#define __SVPWM_H__

#include "main.h"

/**
 * @file    svpwm.h
 * @brief   空间矢量调制的"占空比计算"部分（纯数学，不碰硬件）
 *
 * 输入：电角度 + 调制比
 * 输出：三相占空比（0.0 ~ 1.0）
 *
 * 实现方式：正弦调制 + 零序分量注入（min-max 法），效果等价于七段式 SVPWM，
 * 母线电压利用率比纯正弦高约 15%，而且不需要查扇区、算作用时间。
 */

/**
 * @brief 由电角度和调制比计算三相占空比
 * @param theta 电角度（弧度，任意值，内部会归一化）
 * @param m     调制比 0.0 ~ 1.0（1.0 对应 SVPWM 线性区上限）
 * @param duty  输出数组，duty[0]=A 相，duty[1]=B 相，duty[2]=C 相
 */
void svpwm_from_angle(float theta, float m, float duty[3]);

#endif // __SVPWM_H__
