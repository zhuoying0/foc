#include "sixstep.h"
#include "bsp_motor_pwm.h"

/**
 * @file    sixstep.c
 * @brief   六步换相状态机（开环强拖）
 *
 * 换相表（120° 导通）：
 *   step0: A+ B-   C 悬空
 *   step1: A+ C-   B 悬空
 *   step2: B+ C-   A 悬空
 *   step3: B+ A-   C 悬空
 *   step4: C+ A-   B 悬空
 *   step5: C+ B-   A 悬空
 * 正转按 0->1->2->3->4->5 循环，反转倒着走。
 *
 * 换相节拍由 TIM7 提供：TIM7 在 APB1，定时器时钟 84 MHz
 *   PSC = 84-1 -> 1 MHz 计数；ARR = 100-1 -> 10 kHz 中断（每 100 us 一次）
 */

#define STEP_TICK_HZ        10000U
#define STEP_MIN_PERIOD_US  200U
#define STEP_MAX_PERIOD_US  100000U

/*
 * 调试开关：>= 0 时固定输出该步、上桥 100% 常通、不换相；-1 表示正常换相。
 * 验证三相桥：
 *   step 0 -> A 上桥常通 / B 下桥常通 / C 悬空   （验 B 低侧）
 *   step 1 -> A 上桥常通 / C 下桥常通 / B 悬空   （验 C 低侧）
 *   step 3 -> B 上桥常通 / A 下桥常通 / C 悬空   （验 A 低侧）
 * 注意：duty 被强制为 100%，会通直流，测试时请断开电机；测完改回 -1。
 */
#define DEBUG_STATIC_STEP   (-1)

typedef struct {
    phase_t high;   // 上桥斩波相
    phase_t low;    // 下桥常通相
    phase_t flo;    // 悬空相
} step_entry_t;

static const step_entry_t k_step_table[6] = {
    { PHASE_A, PHASE_B, PHASE_C },  // A+ B-
    { PHASE_A, PHASE_C, PHASE_B },  // A+ C-
    { PHASE_B, PHASE_C, PHASE_A },  // B+ C-
    { PHASE_B, PHASE_A, PHASE_C },  // B+ A-
    { PHASE_C, PHASE_A, PHASE_B },  // C+ A-
    { PHASE_C, PHASE_B, PHASE_A },  // C+ B-
};

static TIM_HandleTypeDef htim7;

static uint8_t  g_step        = 0;
static int8_t   g_dir         = 1;
static float    g_duty        = 0.10f;
static uint32_t g_period_tick = 200;    // 200 x 100us = 20 ms
static uint32_t g_tick_cnt    = 0;
static uint8_t  g_running     = 0;

/**
 * @brief 把当前 step 翻译成三相输出
 */
static void sixstep_apply(void)
{
    const step_entry_t *s = &k_step_table[g_step];
    phase_t p;

    for (p = PHASE_A; p <= PHASE_C; p++) {
        if (p == s->high) {
            bsp_motor_pwm_set_duty(p, g_duty);
            bsp_motor_pwm_set_output(p, PHASE_OUT_PWM_HIGH);
        } else if (p == s->low) {
            bsp_motor_pwm_set_output(p, PHASE_OUT_LOW_ON);
        } else {
            bsp_motor_pwm_set_output(p, PHASE_OUT_FLOAT);
        }
    }
}

/**
 * @brief 10 kHz 中断里调用：到点就换下一步
 */
static void sixstep_tick_isr(void)
{
    if (!g_running) return;

    if (++g_tick_cnt >= g_period_tick) {
        g_tick_cnt = 0;
        g_step = (uint8_t)((g_step + (g_dir > 0 ? 1 : 5)) % 6);
        sixstep_apply();
    }
}

void sixstep_init(void)
{
    __HAL_RCC_TIM7_CLK_ENABLE();

    htim7.Instance               = TIM7;
    htim7.Init.Prescaler         = 84U - 1U;   // 84 MHz / 84 = 1 MHz
    htim7.Init.CounterMode       = TIM_COUNTERMODE_UP;
    htim7.Init.Period            = (STEP_TICK_HZ / 100U) - 1U;  // 99 -> 10 kHz
    htim7.Init.ClockDivision     = TIM_CLOCKDIVISION_DIV1;
    htim7.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
    if (HAL_TIM_Base_Init(&htim7) != HAL_OK) {
        Error_Handler();
    }

    HAL_NVIC_SetPriority(TIM7_IRQn, 2, 0);
    HAL_NVIC_EnableIRQ(TIM7_IRQn);

    g_step = 0;
    g_dir  = 1;
    g_duty = 0.10f;
    g_period_tick = 200;
    g_tick_cnt = 0;
    g_running = 0;
}

void sixstep_set_duty(float duty)
{
    if (duty < 0.0f)  duty = 0.0f;
    if (duty > 0.95f) duty = 0.95f;   // 留一点余量给自举电容充电

    g_duty = duty;

    if (g_running) {
        sixstep_apply();
    }
}

void sixstep_set_period_us(uint32_t us)
{
    if (us < STEP_MIN_PERIOD_US)   us = STEP_MIN_PERIOD_US;
    if (us > STEP_MAX_PERIOD_US)   us = STEP_MAX_PERIOD_US;

    g_period_tick = us / (1000000U / STEP_TICK_HZ);   // 100 us 一个 tick
    if (g_period_tick == 0) g_period_tick = 1;
}

uint32_t sixstep_get_period_us(void)
{
    /* 反算：tick 数 x 每 tick 的微秒数。因为 tick 是整数，
       设进去的值会被量化，这里返回的是真正生效的那个周期。 */
    return g_period_tick * (1000000U / STEP_TICK_HZ);
}

void sixstep_set_dir(int8_t dir)
{
    g_dir = (dir >= 0) ? 1 : -1;
}

void sixstep_start(void)
{
    g_step = 0;
    g_tick_cnt = 0;
    g_running = 1;

#if DEBUG_STATIC_STEP >= 0
    /* 静态验证：固定到指定步、上桥常通，不启动换相定时器 */
    g_step = (uint8_t)DEBUG_STATIC_STEP;
    g_duty = 1.0f;
    sixstep_apply();
    bsp_motor_pwm_enable();
    return;
#else
    sixstep_apply();
    bsp_motor_pwm_enable();

    HAL_TIM_Base_Start_IT(&htim7);
#endif
}

void sixstep_stop(void)
{
    g_running = 0;

    HAL_TIM_Base_Stop_IT(&htim7);
    bsp_motor_pwm_disable();
}

uint8_t sixstep_get_step(void)
{
    return g_step;
}

/**
 * @brief TIM7 更新中断
 * @note  直接清标志处理，不走 HAL 的回调链，避免和后续 ADC 中断抢回调
 */
void TIM7_IRQHandler(void)
{
    if (TIM7->SR & TIM_SR_UIF) {
        TIM7->SR = ~TIM_SR_UIF;
        sixstep_tick_isr();
    }
}
