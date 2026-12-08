#ifndef __BSP_LCD_PORT_H__
#define __BSP_LCD_PORT_H__

#include "main.h"

/**
 * @file    bsp_lcd_port.h
 * @brief   LCD 端口层：TFT（1.14" 135x240 / 13pin）的引脚与软件 SPI 时序
 *
 * 【为什么是软件 SPI】
 *   STM32F405 只有 SPI1 / SPI2 / SPI3 三个 SPI 外设，没有 SPI4/SPI5/SPI6
 *   （那是 STM32F427/429/437/439、F446 等型号才有的）。板上屏幕的 SCL/SDA 
 *   接在 PE12 / PE14，而这两个脚在 F405 上的复用功能只有：
 *       PE12 -> FSMC_D9  / FSMC_DA9  / TIM1_CH3N
 *       PE14 -> FSMC_D11 / FSMC_DA11 / TIM1_CH4
 *   没有任何 SPI 的 SCK/MOSI 复用，所以硬件 SPI 用不了，只能 GPIO 翻转模拟时序。
 *   依据：DS8626（F405/407 特性表只有 3 个 SPI）、RM0090 里 SPI4/5/6 章节只对
 *        F42x/F43x 有效、本工程 stm32f405xx.h 与 stm32f4xx_hal_gpio_ex.h 的
 *        F405 分支里也都没有 SPI4 相关定义（这两个文件是 ST 原版，没有裁剪）。
 *
 * 【硬件连接】（foc双驱板 U3，原理图网络名前缀 SRC_）
 *   屏脚 3  SDA -> PE14  普通推挽输出，软件 MOSI
 *   屏脚 4  SCL -> PE12  普通推挽输出，软件 SCK
 *   屏脚 5  DC  -> PE9   普通推挽输出
 *   屏脚 6  RES -> PE10  普通推挽输出
 *   屏脚 7  CS  -> PE11  普通推挽输出
 *   屏脚 11 LEDK-> R17(10R) -> Q1(KRC116S) 集电极，Q1 基极 <- PE15，射极 -> GND
 *   屏脚 8/13 GND，屏脚 10/12 VCC(3.3V)，屏脚 1/2/9 NC
 *
 * 【本层边界】只做引脚方向/电平 + 一个字节/一个像素的时序原语，不含 ST7789 命令、
 *   不含初始化序列、不含画点填充。上层拿 lcd_spi_tx8() 自己拼帧。
 */

/* ---------- 引脚定义 ---------- */
#define LCD_PORT            GPIOE
#define LCD_PIN_SCK         GPIO_PIN_12   /* 软件 SCK  */
#define LCD_PIN_MOSI        GPIO_PIN_14   /* 软件 MOSI */
#define LCD_PIN_DC          GPIO_PIN_9    /* 命令/数据 */
#define LCD_PIN_RES         GPIO_PIN_10   /* 复位，低有效 */
#define LCD_PIN_CS          GPIO_PIN_11   /* 片选，低有效 */
#define LCD_PIN_BL          GPIO_PIN_15   /* 背光，高点亮（经 Q1） */

/* ---------- 控制脚操作（BSRR 置位/复位，单条指令） ---------- */
static inline void lcd_cs_low(void)   { LCD_PORT->BSRR = (uint32_t)LCD_PIN_CS  << 16; }
static inline void lcd_cs_high(void)  { LCD_PORT->BSRR = LCD_PIN_CS;  }
static inline void lcd_dc_cmd(void)   { LCD_PORT->BSRR = (uint32_t)LCD_PIN_DC  << 16; }
static inline void lcd_dc_data(void)  { LCD_PORT->BSRR = LCD_PIN_DC;  }
static inline void lcd_res_low(void)  { LCD_PORT->BSRR = (uint32_t)LCD_PIN_RES << 16; }
static inline void lcd_res_high(void) { LCD_PORT->BSRR = LCD_PIN_RES; }

/* ---------- 软件 SPI 时序原语 ----------
 * 模式 0：SCK 空闲低，数据在 SCK 上升沿被屏采样，MSB first。
 * 用 BSRR 直接置位/复位，一次写就是一条 STR 指令，比 HAL_GPIO_WritePin 快得多。
 * always_inline 是必须的：工程用 -O0 编译，普通 static inline 在 -O0 下不会内联，
 * 每个 bit 都变成一次函数调用，速度会掉一个数量级。
 *
 * 速率：-O0 下每 bit 约 20 条指令，实测 4~8 MHz；工程改 -O2 后能到 10 MHz 以上。
 *       135x240x2 = 64800 字节/全屏，即 0.1 s 量级刷一屏（做参数显示够用）。
 */
__attribute__((always_inline)) static inline void lcd_spi_tx8(uint8_t b)
{
    for (uint8_t i = 0; i < 8U; i++) {
        if (b & 0x80U) {
            LCD_PORT->BSRR = LCD_PIN_MOSI;                    /* MOSI = 1 */
        } else {
            LCD_PORT->BSRR = (uint32_t)LCD_PIN_MOSI << 16;    /* MOSI = 0 */
        }
        LCD_PORT->BSRR = LCD_PIN_SCK;                         /* SCK 上升沿，屏采样 */
        LCD_PORT->BSRR = (uint32_t)LCD_PIN_SCK << 16;         /* SCK 下降沿 */
        b = (uint8_t)(b << 1);
    }
}

/** @brief 发一个 16 bit 像素值（RGB565），高字节在前 */
__attribute__((always_inline)) static inline void lcd_spi_tx16(uint16_t v)
{
    lcd_spi_tx8((uint8_t)(v >> 8));
    lcd_spi_tx8((uint8_t)(v & 0xFFU));
}

/** @brief 只配置 GPIO（PE9~PE12、PE14、PE15 全部推挽输出），不做任何 SPI 动作 */
void bsp_lcd_port_gpio_init(void);

/** @brief 引脚配好；初始状态：CS=1、DC=0、RES=1、背光灭、SCK=0 */
void bsp_lcd_port_init(void);

/** @brief 背光开关，1 = 点亮 */
void bsp_lcd_port_backlight(uint8_t on);

/** @brief 硬件复位时序：RES 低 10 ms -> 高，再等 120 ms 让内部稳压器稳定 */
void bsp_lcd_port_reset(void);

#endif // __BSP_LCD_PORT_H__
