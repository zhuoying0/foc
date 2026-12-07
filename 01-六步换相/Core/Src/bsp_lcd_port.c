#include "bsp_lcd_port.h"

/**
 * @file    bsp_lcd_port.c
 * @brief   LCD 端口层：TFT（1.14" 135x240 / 13pin）引脚配置与软件 SPI
 *
 * 只有 GPIO，没有 SPI 外设：F405 的 PE12/PE14 没有 SPI 复用功能，
 * 时序由 bsp_lcd_port.h 里的 lcd_spi_tx8() 用 BSRR 翻转产生。
 *
 * 这一层只负责"电平和方向对不对"，不关心屏里画什么。
 * 写完这一层，用万用表/示波器就能逐根验证：
 *   - PE11 常高（未选中）        - PE9 拉低/拉高应能切命令/数据
 *   - PE10 高（不复位）          - PE15 拉高时背光点亮（Q1 导通）
 *   - PE12 空闲低，发数据时有方波，PE14 跟随数据位变化
 */

/**
 * @brief 配置 PE9~PE12 / PE14 / PE15 为推挽输出
 *
 * 先把输出电平写进 ODR 再切模式，避免初始化瞬间 CS 抖动一下选中屏幕、
 * 或者 RES 抖出一个窄脉冲把屏复位掉。
 *
 * 速度档：SCK/MOSI 用 VERY_HIGH（50 MHz），保证翻转边沿够陡；
 *         四根控制脚用 HIGH 即可，它们不需要高速。
 */
void bsp_lcd_port_gpio_init(void)
{
    GPIO_InitTypeDef gpio = {0};

    __HAL_RCC_GPIOE_CLK_ENABLE();

    /* 初始电平：CS=1（不选中）、RES=1（不复位）、DC=0（命令）、BL=0（背光灭）、SCK=0 */
    HAL_GPIO_WritePin(LCD_PORT, LCD_PIN_CS | LCD_PIN_RES, GPIO_PIN_SET);
    HAL_GPIO_WritePin(LCD_PORT, LCD_PIN_DC | LCD_PIN_BL | LCD_PIN_SCK | LCD_PIN_MOSI,
                      GPIO_PIN_RESET);

    /* 四根控制脚 */
    gpio.Mode  = GPIO_MODE_OUTPUT_PP;
    gpio.Pull  = GPIO_NOPULL;
    gpio.Speed = GPIO_SPEED_FREQ_HIGH;
    gpio.Pin   = LCD_PIN_CS | LCD_PIN_DC | LCD_PIN_RES | LCD_PIN_BL;
    HAL_GPIO_Init(LCD_PORT, &gpio);

    /* 软件 SPI 的两根信号脚：也是普通推挽输出，只是速度拉满 */
    gpio.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
    gpio.Pin   = LCD_PIN_SCK | LCD_PIN_MOSI;
    HAL_GPIO_Init(LCD_PORT, &gpio);
}

void bsp_lcd_port_init(void)
{
    bsp_lcd_port_gpio_init();
}

void bsp_lcd_port_backlight(uint8_t on)
{
    HAL_GPIO_WritePin(LCD_PORT, LCD_PIN_BL, on ? GPIO_PIN_SET : GPIO_PIN_RESET);
}

/**
 * @brief ST7789 硬件复位
 *
 * 手册要求：RES 低至少 10 us；这里给 10 ms 留余量。
 * 释放后要等 120 ms（SLPOUT 之前内部稳压/振荡器建立），否则首批命令会丢。
 */
void bsp_lcd_port_reset(void)
{
    lcd_res_low();
    HAL_Delay(10);
    lcd_res_high();
    HAL_Delay(120);
}
