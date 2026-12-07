#include "bsp_motor_pwm.h"

/**
 * @file    bsp_motor_pwm.c
 * @brief   电机 PWM 端口层：TIM1 三相互补
 *
 * 时钟：TIM1 挂在 APB2，APB2 = 84 MHz，定时器时钟 = 2 x APB2 = 168 MHz
 * 频率：中心对齐模式下 f_pwm = f_tim / (2 x (ARR+1))
 *       168 MHz / (2 x 4200) = 20 kHz
 * 死区：tDTS = 1/168 MHz ≈ 5.95 ns
 *       DTG = 0x94 = 0b1001_0100，DTG[7:5]=100 -> DT = (64 + DTG[5:0]) x 2 x tDTS
 *       = (64 + 20) x 2 x 5.95 ns ≈ 1.0 us
 */

#define PWM_ARR        4199U
#define PWM_DEADTIME   0x94U

static TIM_HandleTypeDef htim1;

/**
 * @brief 直接操作 CCER 控制某相上下桥输出的通断
 */
static void phase_output(phase_t ph, uint8_t hi_en, uint8_t lo_en)
{
    uint32_t ccer = TIM1->CCER;
    uint32_t bit_hi;
    uint32_t bit_lo;

    switch (ph) {
        case PHASE_A: bit_hi = TIM_CCER_CC1E; bit_lo = TIM_CCER_CC1NE; break;
        case PHASE_B: bit_hi = TIM_CCER_CC2E; bit_lo = TIM_CCER_CC2NE; break;
        default:      bit_hi = TIM_CCER_CC3E; bit_lo = TIM_CCER_CC3NE; break;
    }

    if (hi_en) ccer |= bit_hi;  else ccer &= ~bit_hi;
    if (lo_en) ccer |= bit_lo;  else ccer &= ~bit_lo;

    TIM1->CCER = ccer;
}

static void motor_pwm_gpio_init(void)
{
    GPIO_InitTypeDef gpio = {0};

    __HAL_RCC_GPIOA_CLK_ENABLE();
    __HAL_RCC_GPIOB_CLK_ENABLE();

    gpio.Mode       = GPIO_MODE_AF_PP;
    gpio.Pull       = GPIO_NOPULL;
    gpio.Speed      = GPIO_SPEED_FREQ_VERY_HIGH;
    gpio.Alternate  = GPIO_AF1_TIM1;

    /* 上桥：PA8 / PA9 / PA10 */
    gpio.Pin = GPIO_PIN_8 | GPIO_PIN_9 | GPIO_PIN_10;
    HAL_GPIO_Init(GPIOA, &gpio);

    /* 下桥：PB13 / PB14 / PB15 */
    gpio.Pin = GPIO_PIN_13 | GPIO_PIN_14 | GPIO_PIN_15;
    HAL_GPIO_Init(GPIOB, &gpio);
}

void bsp_motor_pwm_init(void)
{
    TIM_OC_InitTypeDef oc = {0};
    TIM_BreakDeadTimeConfigTypeDef bdt = {0};

    motor_pwm_gpio_init();

    __HAL_RCC_TIM1_CLK_ENABLE();

    htim1.Instance               = TIM1; /* TIM1 实例 */
    htim1.Init.Prescaler         = 0;   /* 168 MHz 不分频 */
    htim1.Init.CounterMode       = TIM_COUNTERMODE_CENTERALIGNED1;/* 中心对齐模式 */
    htim1.Init.Period            = PWM_ARR; /* 周期 */
    htim1.Init.ClockDivision     = TIM_CLOCKDIVISION_DIV1;
    htim1.Init.RepetitionCounter = 0; /* 重复计数 */
    htim1.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_ENABLE; /* 自动重载预加载 */
    if (HAL_TIM_PWM_Init(&htim1) != HAL_OK) {
        Error_Handler();
    }

    oc.OCMode       = TIM_OCMODE_PWM1;
    oc.Pulse        = 0;
    oc.OCPolarity   = TIM_OCPOLARITY_HIGH;
    oc.OCNPolarity  = TIM_OCNPOLARITY_HIGH;
    oc.OCFastMode   = TIM_OCFAST_DISABLE;
    oc.OCIdleState  = TIM_OCIDLESTATE_RESET;
    oc.OCNIdleState = TIM_OCNIDLESTATE_RESET;

    if (HAL_TIM_PWM_ConfigChannel(&htim1, &oc, TIM_CHANNEL_1) != HAL_OK) Error_Handler();
    if (HAL_TIM_PWM_ConfigChannel(&htim1, &oc, TIM_CHANNEL_2) != HAL_OK) Error_Handler();
    if (HAL_TIM_PWM_ConfigChannel(&htim1, &oc, TIM_CHANNEL_3) != HAL_OK) Error_Handler();

    /* 死区与刹车：AOE 关掉，出故障后必须由软件显式重新使能 */
    bdt.OffStateRunMode  = TIM_OSSR_ENABLE;
    bdt.OffStateIDLEMode = TIM_OSSI_ENABLE;
    bdt.LockLevel        = TIM_LOCKLEVEL_OFF;
    bdt.DeadTime         = PWM_DEADTIME;
    bdt.BreakState       = TIM_BREAK_DISABLE;
    bdt.BreakPolarity    = TIM_BREAKPOLARITY_HIGH;
    bdt.AutomaticOutput  = TIM_AUTOMATICOUTPUT_DISABLE;
    if (HAL_TIMEx_ConfigBreakDeadTime(&htim1, &bdt) != HAL_OK) {
        Error_Handler();
    }

    /* 启动计数器与三路 PWM 通道（此时 MOE 仍为 0，引脚不会有输出） */
    HAL_TIM_PWM_Start(&htim1, TIM_CHANNEL_1);
    HAL_TIM_PWM_Start(&htim1, TIM_CHANNEL_2);
    HAL_TIM_PWM_Start(&htim1, TIM_CHANNEL_3);
    HAL_TIMEx_PWMN_Start(&htim1, TIM_CHANNEL_1);
    HAL_TIMEx_PWMN_Start(&htim1, TIM_CHANNEL_2);
    HAL_TIMEx_PWMN_Start(&htim1, TIM_CHANNEL_3);

    /* 把三相全部设为悬空，避免上电瞬间乱发波 */
    bsp_motor_pwm_set_output(PHASE_A, PHASE_OUT_FLOAT);
    bsp_motor_pwm_set_output(PHASE_B, PHASE_OUT_FLOAT);
    bsp_motor_pwm_set_output(PHASE_C, PHASE_OUT_FLOAT);

    __HAL_TIM_MOE_DISABLE(&htim1);
}

void bsp_motor_pwm_set_duty(phase_t ph, float duty)
{
    uint32_t ccr;

    if (duty < 0.0f) duty = 0.0f;
    if (duty > 1.0f) duty = 1.0f;

    ccr = (uint32_t)(duty * (float)(PWM_ARR + 1U));

    switch (ph) {
        case PHASE_A: __HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_1, ccr); break;
        case PHASE_B: __HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_2, ccr); break;
        default:      __HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_3, ccr); break;
    }
}

void bsp_motor_pwm_set_output(phase_t ph, phase_out_t mode)
{
    switch (mode) {
        case PHASE_OUT_PWM_HIGH:
            /*
             * 互补输出两路都开，占空比决定谁导通：
             *   duty = d   -> 上桥 d%，下桥 (1-d)%（同步整流）
             *   duty = 0   -> 上桥常关，下桥常通
             *   duty = 1   -> 上桥常通，下桥常关
             * 死区由 BDTR 自动插入，不会直通。
             */
            phase_output(ph, 1, 1);
            break;

        case PHASE_OUT_LOW_ON:
            bsp_motor_pwm_set_duty(ph, 0.0f);   /* CCR = 0 -> 上桥 0%，下桥 100% */
            phase_output(ph, 1, 1);
            break;

        case PHASE_OUT_FLOAT:
        default:
            phase_output(ph, 0, 0);
            break;
    }
}

void bsp_motor_pwm_enable(void)
{
    /*
     * 高级定时器必须置 MOE 才有输出。
     * 注意这里不要再调 HAL_TIM_PWM_Start：它会把三相 CCxE/CCxNE 全部置 1，
     * 覆盖掉 sixstep 刚设好的"悬空 / 下桥常通"状态，等于三相上下管全开。
     * 计数器与通道在 bsp_motor_pwm_init() 里已经启动，这里只开门。
     */
    __HAL_TIM_MOE_ENABLE(&htim1);
}

void bsp_motor_pwm_disable(void)
{
    __HAL_TIM_MOE_DISABLE(&htim1);

    bsp_motor_pwm_set_output(PHASE_A, PHASE_OUT_FLOAT);
    bsp_motor_pwm_set_output(PHASE_B, PHASE_OUT_FLOAT);
    bsp_motor_pwm_set_output(PHASE_C, PHASE_OUT_FLOAT);
}

uint32_t bsp_motor_pwm_get_arr(void)
{
    return PWM_ARR;
}
