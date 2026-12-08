#include "vf.h"
#include "bsp_motor_pwm.h"
#include "spwm.h"

/**
 * @file    vf.c
 * @brief   开环 V/F 控制（恒压频比）
 *
 * 结构（每 100 µs 一拍）：
 *   TIM6 10 kHz 中断
 *     ├─ 频率斜坡：让实际频率慢慢逼近目标频率（10 Hz/s）
 *     ├─ 角度累加：θ += 2π·f·Ts，并归一化到 [0, 2π)
 *     ├─ V/f 曲线：m = BOOST + SLOPE·f，再换成相电压峰值 ud = 0.5·m·Vdc
 *     └─ spwm_uvw() 算出三相占空比，写进 TIM1 的 CCR
 *
 * 为什么要有低频补偿（BOOST）：
 *   绕组有电阻，低频时反电动势很小，电流几乎全靠"电压 ÷ 电阻"决定。
 *   严格按 V/f 线性的话 0 Hz 时电压也是 0，电机没有转矩、起不来。
 *   所以低频段额外抬一点电压。
 *
 * 为什么先写 50% 再开 MOE：
 *   SPWM 是三相同时斩波（不像六步换相有"悬空相"），
 *   如果带着 0/100% 的占空比直接开输出，等于给电机一个满幅矢量，
 *   冲击电流很大。三相都 50% 时线电压为 0，是"零矢量"状态。
 */

#define TWO_PI  6.28318530718f

static TIM_HandleTypeDef htim6;

/* 中断与主循环共享的状态，全部 volatile */
static volatile float   g_theta   = 0.0f;   /* 电角度（rad） */
static volatile float   g_freq    = 0.0f;   /* 当前频率（Hz，爬坡中） */
static volatile float   g_target  = 0.0f;   /* 目标频率（Hz） */
static volatile float   g_mod     = 0.0f;   /* 当前调制比 */
static volatile int8_t  g_dir     = 1;      /* +1 正转 / -1 反转 */
static volatile uint8_t g_running = 0U;     /* 1 = 正在输出 */

/**
 * @brief 一拍控制：斜坡 → 角度 → V/F → SVPWM → 写 CCR
 */
void vf_tick(void)
{
    float duty[3];
    float m, ud;

    if (!g_running) return;

    /* 1. 频率斜坡：每拍最多走 RAMP·Ts = 1 mHz */
    if (g_freq < g_target) {
        g_freq += VF_RAMP_HZ_PER_S * VF_TS;
        if (g_freq > g_target) g_freq = g_target;
    } else if (g_freq > g_target) {
        g_freq -= VF_RAMP_HZ_PER_S * VF_TS;
        if (g_freq < g_target) g_freq = g_target;
    }

    /* 2. 角度累加：频率为 0 时角度保持不动，避免原地抖动 */
    if (g_freq > 0.001f) {
        g_theta += TWO_PI * g_freq * VF_TS * (float)g_dir;
        if (g_theta >= TWO_PI)      g_theta -= TWO_PI;
        else if (g_theta < 0.0f)    g_theta += TWO_PI;
    }

    /* 3. V/f 曲线：调制比随频率线性上升，低频靠 BOOST 抬起来 */
    m = VF_BOOST + VF_SLOPE * g_freq;
    if (m > VF_M_MAX) m = VF_M_MAX;
    if (m < 0.0f)     m = 0.0f;
    g_mod = m;

    /* 4. 调制比 → 相电压峰值（伏特），再交给 spwm 算占空比 */
    ud = 0.5f * m * VF_VDC_NOMINAL;
    spwm_uvw(ud, 0.0f, g_theta, VF_VDC_NOMINAL, duty);

    bsp_motor_pwm_set_duty(PHASE_A, duty[0]);
    bsp_motor_pwm_set_duty(PHASE_B, duty[1]);
    bsp_motor_pwm_set_duty(PHASE_C, duty[2]);
}

/**
 * @brief 初始化 TIM6 为 10 kHz 节拍，只配不启动
 *
 * TIM6 挂在 APB1（PCLK1 = 42 MHz），定时器时钟是它的 2 倍 = 84 MHz。
 * PSC = 84-1 → 1 MHz；ARR = 100-1 → 10 kHz。
 */
void vf_init(void)
{
    __HAL_RCC_TIM6_CLK_ENABLE();

    htim6.Instance               = TIM6;
    htim6.Init.Prescaler         = 84U - 1U;
    htim6.Init.CounterMode       = TIM_COUNTERMODE_UP;
    htim6.Init.Period            = (uint32_t)(1000000.0f / VF_TICK_HZ) - 1U;
    htim6.Init.ClockDivision     = TIM_CLOCKDIVISION_DIV1;
    htim6.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
    if (HAL_TIM_Base_Init(&htim6) != HAL_OK) {
        Error_Handler();
    }

    /* 优先级低于按键扫描所在的 SysTick（默认 0），
       保证 10 kHz 节拍不会把 1 ms 的按键扫描拖乱 */
    HAL_NVIC_SetPriority(TIM6_DAC_IRQn, 2, 0);
    HAL_NVIC_EnableIRQ(TIM6_DAC_IRQn);

    g_theta   = 0.0f;
    g_freq    = 0.0f;
    g_target  = 0.0f;
    g_mod     = 0.0f;
    g_dir     = 1;
    g_running = 0U;
}

/**
 * @brief 启动输出：零矢量 → 三相互补 PWM → MOE → 开节拍
 */
void vf_start(void)
{
    g_theta   = 0.0f;
    g_freq    = 0.0f;
    g_mod     = 0.0f;
    g_running = 1U;

    /* ① 三相先都 50%：同电位，线电压为 0 */
    bsp_motor_pwm_set_duty(PHASE_A, 0.5f);
    bsp_motor_pwm_set_duty(PHASE_B, 0.5f);
    bsp_motor_pwm_set_duty(PHASE_C, 0.5f);

    /* ② 三相全部进入互补 PWM（上下桥都使能，靠占空比决定谁导通） */
    bsp_motor_pwm_set_output(PHASE_A, PHASE_OUT_PWM_HIGH);
    bsp_motor_pwm_set_output(PHASE_B, PHASE_OUT_PWM_HIGH);
    bsp_motor_pwm_set_output(PHASE_C, PHASE_OUT_PWM_HIGH);

    /* ③ 置 MOE，再开节拍 */
    bsp_motor_pwm_enable();
    HAL_TIM_Base_Start_IT(&htim6);
}

/**
 * @brief 停止输出
 */
void vf_stop(void)
{
    g_running = 0U;
    g_freq    = 0.0f;
    g_mod     = 0.0f;

    HAL_TIM_Base_Stop_IT(&htim6);
    bsp_motor_pwm_disable();
}

/**
 * @brief TIM6 中断服务：判标志 → 清标志 → 跑一拍
 *
 * 不走 HAL_TIM_IRQHandler，是为了省掉一层回调间接调用。
 * 10 kHz 下每拍都进来，能省则省。
 */
void vf_irq_handler(void)
{
    if (__HAL_TIM_GET_FLAG(&htim6, TIM_FLAG_UPDATE) != RESET &&
        __HAL_TIM_GET_IT_SOURCE(&htim6, TIM_IT_UPDATE) != RESET)
    {
        __HAL_TIM_CLEAR_IT(&htim6, TIM_IT_UPDATE);
        vf_tick();
    }
}

void vf_set_target_hz(float hz)
{
    if (hz < 0.0f)        hz = 0.0f;
    if (hz > VF_F_MAX)    hz = VF_F_MAX;
    g_target = hz;
}

void vf_set_dir(int8_t dir)
{
    g_dir = (dir >= 0) ? 1 : -1;
}

float vf_get_target_hz(void) { return g_target; }
float vf_get_hz(void)        { return g_freq; }
float vf_get_modulation(void){ return g_mod; }
uint8_t vf_is_running(void)  { return g_running; }
