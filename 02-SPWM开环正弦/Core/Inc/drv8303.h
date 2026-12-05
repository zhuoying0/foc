#ifndef __DRV8303_H__
#define __DRV8303_H__

#include "main.h"

/**
 * @file    drv8303.h
 * @brief   DRV8303 三相栅极驱动器：使能、SPI 配置与故障读取
 *
 * 硬件连接（foc双驱板 U3）：
 *   SPI1_SCK  PC10    SPI1_MISO PC11    SPI1_MOSI PC12   (AF5)
 *   M0_nCS    PC13    M1_nCS    PC14    （本文件只管 M0）
 *   EN_GATE   PB12    nFAULT    PD2
 *
 * 注意：PC13/PC14 属于备份域，驱动能力只有 3 mA，SPI 时钟不要超过 5 MHz。
 */

#define DRV8303_REG_STATUS1   0x00U   /* 故障状态 */
#define DRV8303_REG_CTRL1     0x01U   /* 栅极驱动电流 / PWM 模式 / 过流阈值 */
#define DRV8303_REG_CTRL2     0x02U   /* 过流模式 / OCTW 等 */

/** @brief 初始化 EN_GATE / nFAULT / CS 引脚与 SPI1 */
void drv8303_init(void);

/** @brief 使能或关闭栅极驱动器（内部含 1 ms 电荷泵建立延时） */
void drv8303_enable(uint8_t on);

/** @brief 写寄存器，data 只取低 11 位 */
void drv8303_write_reg(uint8_t addr, uint16_t data);

/** @brief 读寄存器，返回低 11 位数据 */
uint16_t drv8303_read_reg(uint8_t addr);

/** @brief 读故障状态寄存器（STATUS1） */
uint16_t drv8303_read_status(void);

/** @brief 读 nFAULT 引脚：1 表示有故障 */
uint8_t drv8303_is_fault(void);

#endif // __DRV8303_H__
