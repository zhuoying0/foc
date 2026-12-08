#ifndef __DRV_KEY_H__
#define __DRV_KEY_H__

#include "stdint.h"
#include "bsp_key_port.h" // 板级按键端口（引脚、极性、时间参数）

// 基础事件
#define KEY_HOLD        (0x01) // 按住
#define KEY_EVENT_DOWN  (0x02) // 按下
#define KEY_EVENT_UP    (0x04) // 抬起
// 高级事件
#define KEY_SINGLE      (0x08) // 单击
#define KEY_DOUBLE      (0x10) // 双击
#define KEY_LPRESS      (0x20) // 长按
#define KEY_REPEAT      (0x40) // 重复

/**
 * @brief 初始化按键驱动
 * @note  会清除所有内部状态
 */
void key_init(void);

/**
 * @brief 按键任务滴答定时器
 * @note  必须按照 bsp_key_port.h 中定义的 KEY_TICK_MS 周期性调用
 *        本工程在 SysTick_Handler() 里以 1ms 周期调用
 */
void key_tick(void);

// --- 按键 API ---
/**
 * @brief 检查按键事件
 * @param key_index 按键索引 (KEY_UP, KEY_DOWN, ...)
 * @param event     要检查的事件 (KEY_EVENT_DOWN, KEY_SINGLE, ...)
 * @return 1: 事件发生, 0: 事件未发生
 * @note  除了 KEY_HOLD，其他事件在检查后会被自动清除
 */
uint8_t key_check(uint8_t key_index, uint8_t event);

#endif // __DRV_KEY_H__
