#ifndef __BSP_KEY_PORT_H__
#define __BSP_KEY_PORT_H__

#include "main.h"

/**
 * @file    bsp_key_port.h
 * @brief   板级按键端口：五向开关的引脚、极性、初始化与电平读取
 *
 * 本文件只描述"这块板子怎么接按键"，消抖/单击/双击/长按状态机在 drv_key.c。
 */

//=============================================================================
// 1. 定义按键（五向开关 75H6，COM 接 VCC + 下拉输入，按下为高）
//=============================================================================
#define KEY_COUNT 5

#define KEY_UP      0   // KEY 端子 B -> PE4
#define KEY_DOWN    1   // KEY 端子 C -> PE2
#define KEY_LEFT    2   // KEY 端子 A -> PE5
#define KEY_RIGHT   3   // KEY 端子 D -> PE3
#define KEY_CENTER  4   // KEY 端子 KEY -> PE6

//=============================================================================
// 2. 编码器
//=============================================================================
// 板上只有 SPI 磁编接口（CN4/CN6），没有 ABZ 增量编码器，先关闭
#define ENCODER_ENABLE          0

//=============================================================================
// 3. 时间参数（单位：ms）
//=============================================================================
#define KEY_TICK_MS                 1
#define KEY_DEBOUNCE_MS             20
#define LONG_PRESS_THRESHOLD_MS     300
#define DOUBLE_CLICK_THRESHOLD_MS   250
#define REPEAT_THRESHOLD_MS         150

//=============================================================================
// 硬件抽象层（HAL 版）
//=============================================================================
/*
 * 重要：foc双驱 板上五向开关的 COM 端接的是 VCC(3.3V)，不是 GND！
 *   - 未按下：引脚悬空 -> 必须开内部下拉，读 0
 *   - 按下  ：引脚被拉到 3.3V -> 读 1
 * 所以是"高电平有效"，配 GPIO_PULLDOWN。
 * 如果误配成上拉 + 低有效（常见的另一块板写法），按键将永远读不到按下。
 */
#define KEY_PRESSED_STATE   1
#define KEY_RELEASED_STATE  0

#define PIN_KEY_UP_PORT     GPIOE
#define PIN_KEY_UP_PIN      GPIO_PIN_4
#define PIN_KEY_DOWN_PORT   GPIOE
#define PIN_KEY_DOWN_PIN    GPIO_PIN_2
#define PIN_KEY_LEFT_PORT   GPIOE
#define PIN_KEY_LEFT_PIN    GPIO_PIN_5
#define PIN_KEY_RIGHT_PORT  GPIOE
#define PIN_KEY_RIGHT_PIN   GPIO_PIN_3
#define PIN_KEY_CENTER_PORT GPIOE
#define PIN_KEY_CENTER_PIN  GPIO_PIN_6

/**
 * @brief 按键硬件初始化（5 个引脚同属 GPIOE，一次配完）
 */
static inline void bsp_key_port_init(void)
{
    GPIO_InitTypeDef gpio = {0};

    __HAL_RCC_GPIOE_CLK_ENABLE();

    gpio.Mode  = GPIO_MODE_INPUT;
    gpio.Pull  = GPIO_PULLDOWN;   /* COM 接 VCC，必须下拉，未按下读到 0 */
    gpio.Speed = GPIO_SPEED_FREQ_LOW;
    gpio.Pin   = PIN_KEY_UP_PIN | PIN_KEY_DOWN_PIN | PIN_KEY_LEFT_PIN |
                 PIN_KEY_RIGHT_PIN | PIN_KEY_CENTER_PIN;

    HAL_GPIO_Init(GPIOE, &gpio);
}

/**
 * @brief 读取按键状态
 * @param key_index KEY_UP / KEY_DOWN / KEY_LEFT / KEY_RIGHT / KEY_CENTER
 * @return KEY_PRESSED_STATE 或 KEY_RELEASED_STATE
 */
static inline uint8_t bsp_key_port_read(uint8_t key_index)
{
    switch (key_index) {
        case KEY_UP:     return (uint8_t)HAL_GPIO_ReadPin(PIN_KEY_UP_PORT,     PIN_KEY_UP_PIN);
        case KEY_DOWN:   return (uint8_t)HAL_GPIO_ReadPin(PIN_KEY_DOWN_PORT,   PIN_KEY_DOWN_PIN);
        case KEY_LEFT:   return (uint8_t)HAL_GPIO_ReadPin(PIN_KEY_LEFT_PORT,   PIN_KEY_LEFT_PIN);
        case KEY_RIGHT:  return (uint8_t)HAL_GPIO_ReadPin(PIN_KEY_RIGHT_PORT,  PIN_KEY_RIGHT_PIN);
        case KEY_CENTER: {
            /* 五向开关的机械联动：按方向时中心键会被带动，强制返回松开 */
            if ((HAL_GPIO_ReadPin(PIN_KEY_UP_PORT,    PIN_KEY_UP_PIN)    == KEY_PRESSED_STATE) ||
                (HAL_GPIO_ReadPin(PIN_KEY_DOWN_PORT,  PIN_KEY_DOWN_PIN)  == KEY_PRESSED_STATE) ||
                (HAL_GPIO_ReadPin(PIN_KEY_LEFT_PORT,  PIN_KEY_LEFT_PIN)  == KEY_PRESSED_STATE) ||
                (HAL_GPIO_ReadPin(PIN_KEY_RIGHT_PORT, PIN_KEY_RIGHT_PIN) == KEY_PRESSED_STATE)) {
                return KEY_RELEASED_STATE;
            }
            return (uint8_t)HAL_GPIO_ReadPin(PIN_KEY_CENTER_PORT, PIN_KEY_CENTER_PIN);
        }
        default: return KEY_RELEASED_STATE;
    }
}

#endif // __BSP_KEY_PORT_H__
