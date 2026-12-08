#ifndef __SPWM_H__
#define __SPWM_H__

#include "main.h"

/**
 * @file    spwm.h
 * @brief   SPWM 的"占空比计算"部分（纯数学，不碰任何硬件）
 *
 * 对应 B 站《从1开始学习FOC》第2章（克拉克/帕克变换）与第3章（SPWM 驱动）：
 *   Ud/Uq  --反 Park-->  Uα/Uβ  --反 Clarke-->  Ua/Ub/Uc  --归一化-->  duty[3]
 *
 * 本文件不知道 TIM1、不知道死区、不知道母线电压从哪来，
 * 只负责"给定电压矢量 → 三相占空比"这一件事。
 */

/**
 * @brief 由电压矢量计算三相占空比
 *
 * @param ud    d 轴电压（V，相电压峰值意义上的给定值）
 * @param uq    q 轴电压（V）。开环 V/F 时给 0
 * @param theta 电角度（弧度，任意值，内部归一化到 [0, 2π)）
 * @param vdc   母线电压（V），用于把电压换算成占空比
 * @param duty  输出数组，duty[0]=A 相，duty[1]=B 相，duty[2]=C 相，范围 [0.03, 0.97]
 *
 * 说明：三相占空比之和恒为 1.5（等幅值 Clarke 变换的性质），
 *      上板时可用这一点快速判断系数有没有写错。
 */
void spwm_uvw(float ud, float uq, float theta, float vdc, float duty[3]);

#endif // __SPWM_H__
