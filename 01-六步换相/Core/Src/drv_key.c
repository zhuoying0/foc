#include "drv_key.h"
#include "string.h" // 用于 memset

// ========================== 宏定义与参数计算 ==========================

// 确保 Tick 至少为 1，防止除以 0
#if KEY_TICK_MS == 0
    #undef KEY_TICK_MS
    #define KEY_TICK_MS 1
#endif

// 将时间(ms)转换为滴答(ticks)
#define DEBOUNCE_TICKS        (KEY_DEBOUNCE_MS / KEY_TICK_MS)
#define LONG_PRESS_TICKS      (LONG_PRESS_THRESHOLD_MS / KEY_TICK_MS)
#define DOUBLE_CLICK_TICKS    (DOUBLE_CLICK_THRESHOLD_MS / KEY_TICK_MS)
#define REPEAT_TICKS          (REPEAT_THRESHOLD_MS / KEY_TICK_MS)

// 状态机枚举
typedef enum {
    KEY_STATE_IDLE,     // 空闲
    KEY_STATE_PRESSED,  // 按下 (正在长按计时)
    KEY_STATE_RELEASED, // 松开 (正在等待连击)
    KEY_STATE_LONG_PRESS// 长按保持中 (触发重复)
} key_state_machine_t;

// ========================== 内部变量 ==========================

// 全局事件标志
static uint8_t g_key_flags[KEY_COUNT];

// 逻辑层变量
static uint16_t g_key_timers[KEY_COUNT];           // 通用定时器
static key_state_machine_t g_key_sm[KEY_COUNT];    // 逻辑状态机

// 物理层（滤波）变量
static uint8_t g_key_phy_state[KEY_COUNT];         // 滤波后的稳定物理状态 (PRESSED/RELEASED)
static uint8_t g_key_debounce_cnt[KEY_COUNT];      // 滤波计数器

// ========================== 内部函数 ==========================

/**
 * @brief 读取原始硬件电平
 */
static uint8_t key_driver_get_raw_level(uint8_t key_index)
{
    return bsp_key_port_read(key_index);
}

// ========================== 公开 API ==========================

void key_init(void)
{
    bsp_key_port_init();

    memset(g_key_flags, 0, sizeof(g_key_flags));
    memset(g_key_timers, 0, sizeof(g_key_timers));
    memset(g_key_sm, 0, sizeof(g_key_sm));

    // 初始化物理状态为松开
    memset(g_key_phy_state, KEY_RELEASED_STATE, sizeof(g_key_phy_state));
    memset(g_key_debounce_cnt, 0, sizeof(g_key_debounce_cnt));
}

uint8_t key_check(uint8_t key_index, uint8_t event)
{
    if (key_index >= KEY_COUNT) return 0;

    if (g_key_flags[key_index] & event) {
        if (event != KEY_HOLD)
            g_key_flags[key_index] &= ~event; // 清除一次性事件
        return 1;
    }
    return 0;
}

// ========================== 核心处理函数 ==========================

void key_tick(void)
{
    uint8_t i;

    for (i = 0; i < KEY_COUNT; i++)
    {
        // ------------------ A. 物理层滤波 (Robust Debounce) ------------------
        uint8_t raw_state = key_driver_get_raw_level(i);

        if (raw_state != g_key_phy_state[i])
        {
            // 电平不一致，开始/累加消抖计数
            if (g_key_debounce_cnt[i] < DEBOUNCE_TICKS) {
                g_key_debounce_cnt[i]++;
            }
            else {
                // 连续 N 次检测到新电平 -> 确认状态切换
                g_key_phy_state[i] = raw_state;
                g_key_debounce_cnt[i] = 0;

                // 产生基础边缘事件
                if (g_key_phy_state[i] == KEY_PRESSED_STATE) {
                    g_key_flags[i] |= KEY_EVENT_DOWN; // 按下事件
                } else {
                    g_key_flags[i] |= KEY_EVENT_UP;   // 抬起事件
                }
            }
        }
        else {
            // 电平一致，重置消抖计数 (防止噪声累积)
            g_key_debounce_cnt[i] = 0;
        }

        // 处理 KEY_HOLD 标志 (基于稳定状态)
        if (g_key_phy_state[i] == KEY_PRESSED_STATE) {
            g_key_flags[i] |= KEY_HOLD;
        } else {
            g_key_flags[i] &= ~KEY_HOLD;
        }

        // ------------------ B. 逻辑层状态机 (State Machine) ------------------

        // 更新定时器
        if (g_key_timers[i] > 0) {
            g_key_timers[i]--;
        }

        switch (g_key_sm[i])
        {
            case KEY_STATE_IDLE:
                if (g_key_phy_state[i] == KEY_PRESSED_STATE) {
                    g_key_sm[i] = KEY_STATE_PRESSED;
                    g_key_timers[i] = LONG_PRESS_TICKS; // 开始长按计时
                }
                break;

            case KEY_STATE_PRESSED:
                if (g_key_phy_state[i] == KEY_RELEASED_STATE) {
                    // 未达到长按时间就松开了 -> 可能是单击或双击
                    g_key_sm[i] = KEY_STATE_RELEASED;
                    g_key_timers[i] = DOUBLE_CLICK_TICKS; // 开始双击等待计时
                }
                else if (g_key_timers[i] == 0) {
                    // 长按时间到 -> 触发长按
                    g_key_sm[i] = KEY_STATE_LONG_PRESS;
                    g_key_flags[i] |= KEY_LPRESS;
                    g_key_timers[i] = REPEAT_TICKS; // 准备重复触发
                }
                break;

            case KEY_STATE_RELEASED:
                if (g_key_phy_state[i] == KEY_PRESSED_STATE) {
                    // 在双击等待期内又按下了 -> 双击
                    g_key_sm[i] = KEY_STATE_PRESSED;
                    g_key_flags[i] |= KEY_DOUBLE;
                }
                else if (g_key_timers[i] == 0) {
                    // 双击等待超时 -> 确认是单击
                    g_key_sm[i] = KEY_STATE_IDLE;
                    g_key_flags[i] |= KEY_SINGLE;
                }
                break;

            case KEY_STATE_LONG_PRESS:
                if (g_key_phy_state[i] == KEY_RELEASED_STATE) {
                    g_key_sm[i] = KEY_STATE_IDLE;
                }
                else if (g_key_timers[i] == 0) {
                    // 重复触发时间到
                    g_key_flags[i] |= KEY_REPEAT;
                    g_key_timers[i] = REPEAT_TICKS;
                }
                break;
        }
    }
}
