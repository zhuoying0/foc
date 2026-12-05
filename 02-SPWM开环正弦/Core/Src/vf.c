#include "vf.h"
#include "bsp_pwm_tim1.h"
#include "svpwm.h"

/**
 * @file    vf.c
 * @brief   开环 V/F 控制（恒压频比）
 *
 * 结构：
 *   TIM6 每 100 us 进一次中断（10 kHz）
 *     ├─ 频率斜坡：让实际频率慢慢逼近目标频率
 *     ├─ 角度累加：θ += 2π·f·Ts
 *     ├─ 算调制比：m = 低频补偿 + 斜率 × f
 *     └─ SVPWM 算出三相占空比，写进 TIM1 的 CCR
 *
 * 为什么要有低频补偿（BOOST）：
 *   电机绕组有电阻，低频时反电动势很小，电流几乎全靠"电压 ÷ 电阻"决定。
 *   如果严格按 V/f 线性，0 Hz 时电压也是 0，电机就没有转矩、起不来。
 *   所以低频段要额外抬高一点电压，这就是 BOOST。
 */

#define VF_TICK_HZ          10000.0f          /* 控制节拍 10 kHz */

/* ---------------- 可调参数：第一次上电就调这几个 ---------------- */
#define VF_RAMP_HZ_PER_S    10.0f             /* 频率爬坡速度 10 Hz/s */
#define VF_BOOST            0.06f             /* 0 Hz 时的调制比（低频电压补偿） */
#define VF_F_NOMINAL        50.0f             /* 额定电频率（Hz），V/f 曲线的拐点 */
#define VF_M_NOMINAL        0.90f             /* 额定点调制比 */
#define VF_SLOPE            ((VF_M_NOMINAL - VF_BOOST) / VF_F_NOMINAL)
#define VF_M_MAX            0.95f             /* 调制比上限，留 5% 余量 */
#define TWO_PI              6.28318530718f

static TIM_HandleTypeDef htim6;

static volatile float   g_theta      = 0.0f;   /* 电角度（弧度） */
static volatile float   g_freq       = 0.0f;   /* 当前频率 */
static volatile float   g_target     = 0.0f;   /* 目标频率 */
static volatile float   g_mod        = 0.0f;   /* 当前调制比 */
static volatile int8_t  g_dir        = 1;
static volatile uint8_t g_running    = 0;

/**
 * @brief 10 kHz 控制节拍
 */
static void vf_tick(void)
{
    const float ts = 1.0f / VF_TICK_HZ;
    float m;
    float duty[3];

    if (!g_running) return;

    /* 1. 频率斜坡 */
    if (g_freq < g_target) {
        g_freq += VF_RAMP_HZ_PER_S * ts;
        if (g_freq > g_target) g_freq = g_target;
    } else if (g_freq > g_target) {
        g_freq -= VF_RAMP_HZ_PER_S * ts;
        if (g_freq < g_target) g_freq = g_target;
    }

    /* 2. 角度累加（频率为 0 时角度保持不动） */
    if (g_freq > 0.001f) {
        g_theta += TWO_PI * g_freq * ts * (g_dir >= 0 ? 1.0f : -1.0f);
        if (g_theta >= TWO_PI) g_theta -= TWO_PI;
        if (g_theta < 0.0f)    g_theta += TWO_PI;
    }

    /* 3. V/f 曲线 */
    m = VF_BOOST + VF_SLOPE * g_freq;
    if (m > VF_M_MAX) m = VF_M_MAX;
    if (m < 0.0f)     m = 0.0f;
    g_mod = m;

    /* 4. 调制并输出 */
    svpwm_from_angle(g_theta, m, duty);

    bsp_pwm_set_duty(PHASE_A, duty[0]);
    bsp_pwm_set_duty(PHASE_B, duty[1]);
    bsp_pwm_set_duty(PHASE_C, duty[2]);
}

void vf_init(void)
{
    __HAL_RCC_TIM6_CLK_ENABLE();

    htim6.Instance               = TIM6;
    htim6.Init.Prescaler         = 84U - 1U;                    /* 84 MHz / 84 = 1 MHz */
    htim6.Init.CounterMode       = TIM_COUNTERMODE_UP;
    htim6.Init.Period            = (uint32_t)(1000000.0f / VF_TICK_HZ) - 1U;  /* 10 kHz */
    htim6.Init.ClockDivision     = TIM_CLOCKDIVISION_DIV1;
    htim6.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
    if (HAL_TIM_Base_Init(&htim6) != HAL_OK) {
        Error_Handler();
    }

    /* TIM6 与 DAC 共用中断向量 */
    HAL_NVIC_SetPriority(TIM6_DAC_IRQn, 2, 0);
    HAL_NVIC_EnableIRQ(TIM6_DAC_IRQn);

    g_theta   = 0.0f;
    g_freq    = 0.0f;
    g_target  = 0.0f;
    g_mod     = 0.0f;
    g_dir     = 1;
    g_running = 0;
}

void vf_start(void)
{
    g_freq    = 0.0f;
    g_theta   = 0.0f;
    g_mod     = 0.0f;
    g_running = 1;

    /* 三相先给 50% —— 三相同电位，线电压为 0，不会有冲击电流 */
    bsp_pwm_set_duty(PHASE_A, 0.5f);
    bsp_pwm_set_duty(PHASE_B, 0.5f);
    bsp_pwm_set_duty(PHASE_C, 0.5f);

    /* 三相全部进入互补 PWM 模式（两路都使能），不再有"悬空相" */
    bsp_pwm_set_output(PHASE_A, PHASE_OUT_PWM_HIGH);
    bsp_pwm_set_output(PHASE_B, PHASE_OUT_PWM_HIGH);
    bsp_pwm_set_output(PHASE_C, PHASE_OUT_PWM_HIGH);

    bsp_pwm_enable();

    HAL_TIM_Base_Start_IT(&htim6);
}

void vf_stop(void)
{
    g_running = 0;
    g_freq    = 0.0f;
    g_mod     = 0.0f;

    HAL_TIM_Base_Stop_IT(&htim6);
    bsp_pwm_disable();
}

void vf_set_target_hz(float hz)
{
    if (hz < 0.0f)       hz = 0.0f;
    if (hz > VF_F_MAX)   hz = VF_F_MAX;
    g_target = hz;
}

void vf_set_dir(int8_t dir)
{
    g_dir = (dir >= 0) ? 1 : -1;
}

float vf_get_target_hz(void) { return g_target; }
float vf_get_hz(void)        { return g_freq; }
float vf_get_modulation(void){ return g_mod; }

/**
 * @brief TIM6 更新中断（与 DAC 共用向量）
 */
void TIM6_DAC_IRQHandler(void)
{
    if (TIM6->SR & TIM_SR_UIF) {
        TIM6->SR = ~TIM_SR_UIF;
        vf_tick();
    }
}
