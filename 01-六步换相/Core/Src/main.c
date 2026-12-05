/**
  ******************************************************************************
  * @file    Templates/Src/main.c 
  * @author  MCD Application Team
  * @brief   Main program body
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2017 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */

/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include "drv_key.h"
#include "bsp_pwm_tim1.h"
#include "sixstep.h"
#include "drv8303.h"

/*
 * 调试开关：置 1 则上电后自动启动，跳过按键判断。
 * 用来单独验证"PWM + 功率级"是否正常；正常后请改回 0。
 * 注意：置 1 时电机一上电就会转，务必先空载、限流。
 */
#define DEBUG_AUTO_START   1

/*
 * 隔离测试：绕过 TIM1，直接把三个低侧输入 PB13/PB14/PB15 当普通 IO 拉高。
 * 置 1 后上电即执行，三相下桥全开（此时高侧全关，不会直通）。
 * 用万用表量 H8 三个端子：
 *   都变成 0V  -> DRV8303 与 MOS 正常，问题在 TIM1 输出这条路
 *   仍是 1.6V  -> 低侧驱动或 MOS 栅极有问题（芯片/焊接）
 * 测完务必改回 0。
 */
#define DEBUG_FORCE_LOWSIDE 0

/** @addtogroup STM32F4xx_HAL_Examples
  * @{
  */

/** @addtogroup Templates
  * @{
  */ 

/* Private typedef -----------------------------------------------------------*/
/* Private define ------------------------------------------------------------*/
/* Private macro -------------------------------------------------------------*/
/* Private variables ---------------------------------------------------------*/
/* 调试观察用：烧录后在调试器 Watch 窗口查看，期望值依次为
   168000000 / 168000000 / 42000000 / 84000000。确认无误后可删除。 */
volatile uint32_t g_sysclk_hz;
volatile uint32_t g_hclk_hz;
volatile uint32_t g_pclk1_hz;
volatile uint32_t g_pclk2_hz;

/* 电机调试观察用 */
volatile uint32_t g_drv_status;   /* DRV8303 STATUS1，0 表示无故障 */
volatile uint8_t  g_motor_run;    /* 1 = 正在输出 */
volatile uint8_t  g_motor_dir;    /* +1 正转 / -1 反转 */
volatile float    g_motor_duty;   /* 当前占空比 */

/* Private function prototypes -----------------------------------------------*/
static void SystemClock_Config(void);
void Error_Handler(void);

/* Private functions ---------------------------------------------------------*/

/**
  * @brief  Main program
  * @param  None
  * @retval None
  */
int main(void)
{

  /* STM32F4xx HAL library initialization:
       - Configure the Flash prefetch, Flash preread and Buffer caches
       - Systick timer is configured by default as source of time base, but user 
             can eventually implement his proper time base source (a general purpose 
             timer for example or other time source), keeping in mind that Time base 
             duration should be kept 1ms since PPP_TIMEOUT_VALUEs are defined and 
             handled in milliseconds basis.
       - Low Level Initialization
     */
  HAL_Init();
  
  /* Configure the System clock to 168 MHz (HSE 8 MHz bypass -> PLL) */
  SystemClock_Config();
  

  /* 记录时钟，调试器 Watch 窗口可看 */
  g_sysclk_hz = HAL_RCC_GetSysClockFreq();
  g_hclk_hz   = HAL_RCC_GetHCLKFreq();
  g_pclk1_hz  = HAL_RCC_GetPCLK1Freq();
  g_pclk2_hz  = HAL_RCC_GetPCLK2Freq();

  /* ---------- 初始化顺序：按键 -> 驱动芯片 -> PWM -> 换相 ---------- */
  Key_Init();          /* 五向开关 PE2~PE6 */
  drv8303_init();      /* SPI1 + EN_GATE + nFAULT，初始化后保持关断 */
  bsp_pwm_init();      /* TIM1 20 kHz 三相互补，三相悬空 */
  sixstep_init();      /* TIM7 10 kHz 换相节拍 */

  /* 给 DRV8303 上电并读一次状态寄存器，确认 SPI 通路正常 */
  drv8303_enable(1);
  g_drv_status = drv8303_read_status();

  /* 默认参数：10% 占空比、20 ms 一步（很慢，先确认转向） */
  sixstep_set_duty(0.10f);
  sixstep_set_period_us(20000);
  sixstep_set_dir(1);
  g_motor_duty = 0.10f;
  g_motor_dir  = 1;
  g_motor_run  = 0;

#if DEBUG_AUTO_START && !DEBUG_FORCE_LOWSIDE
  if (drv8303_is_fault()) {
    g_drv_status = drv8303_read_status();
  } else {
    sixstep_start();
    g_motor_run = 1;
  }
#endif

#if DEBUG_FORCE_LOWSIDE
  /* 隔离测试：把 PB13/14/15 改成普通推挽输出并拉高，绕开 TIM1。
     此时不启动 PWM，高侧全关，三相下桥同时打开是安全的。 */
  bsp_pwm_disable();
  GPIOB->MODER = (GPIOB->MODER & ~((3U << 26) | (3U << 28) | (3U << 30)))
               | ((1U << 26) | (1U << 28) | (1U << 30));
  GPIOB->BSRR  = (1U << 13) | (1U << 14) | (1U << 15);
#endif

  while (1)
  {
    /* 上 / 下：加速 / 减速（按住会重复触发） */
    if (Key_Check(KEY_UP, KEY_EVENT_DOWN) || Key_Check(KEY_UP, KEY_REPEAT)) {
      g_motor_duty += 0.05f;
      if (g_motor_duty > 0.50f) g_motor_duty = 0.50f;
      sixstep_set_duty(g_motor_duty);
    }
    if (Key_Check(KEY_DOWN, KEY_EVENT_DOWN) || Key_Check(KEY_DOWN, KEY_REPEAT)) {
      g_motor_duty -= 0.05f;
      if (g_motor_duty < 0.05f) g_motor_duty = 0.05f;
      sixstep_set_duty(g_motor_duty);
    }

    /* 左 / 右：反转 / 正转（运行中切换会先停一下） */
    if (Key_Check(KEY_LEFT, KEY_EVENT_DOWN)) {
      g_motor_dir = -1;
      sixstep_set_dir(-1);
    }
    if (Key_Check(KEY_RIGHT, KEY_EVENT_DOWN)) {
      g_motor_dir = 1;
      sixstep_set_dir(1);
    }

    /* 中键：启停 */
    if (Key_Check(KEY_CENTER, KEY_EVENT_DOWN)) {
      if (g_motor_run) {
        sixstep_stop();
        g_motor_run = 0;
      } else {
        if (drv8303_is_fault()) {
          /* 有故障不允许启动，方便调试时抓现场 */
          g_drv_status = drv8303_read_status();
        } else {
          sixstep_start();
          g_motor_run = 1;
        }
      }
    }
  }
}

/**
  * @brief  System Clock Configuration
  *         The system Clock is configured as follow :
  *            System Clock source            = PLL (HSE, bypass mode)
  *            SYSCLK(Hz)                     = 168000000
  *            HCLK(Hz)                       = 168000000
  *            AHB Prescaler                  = 1
  *            APB1 Prescaler                 = 4   (PCLK1 = 42 MHz, 上限)
  *            APB2 Prescaler                 = 2   (PCLK2 = 84 MHz, 上限)
  *            HSE Frequency(Hz)              = 8000000
  *            PLL_M                          = 8
  *            PLL_N                          = 336
  *            PLL_P                          = 2
  *            PLL_Q                          = 7   (48 MHz 供 USB/SDIO)
  *            VDD(V)                         = 3.3
  *            Main regulator output voltage  = Scale1 mode
  *            Flash Latency(WS)              = 5
  *         HSE 为有源晶振（外部时钟输入），因此使用 RCC_HSE_BYPASS 而非 RCC_HSE_ON：
  *         有源晶振自行输出方波，MCU 只从 OSC_IN 接收，OSC_OUT 悬空。
  * @param  None
  * @retval None
  */
static void SystemClock_Config(void)
{
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};

  /* Enable Power Control clock */
  __HAL_RCC_PWR_CLK_ENABLE();

  /* 168 MHz 必须使用 Scale1；Scale2 最高只支持 144 MHz */
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE1);

  /* HSE 8 MHz (bypass) -> PLL -> 168 MHz */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
  RCC_OscInitStruct.HSEState = RCC_HSE_BYPASS;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
  RCC_OscInitStruct.PLL.PLLM = 8;                    /* 8 MHz / 8   = 1 MHz  */
  RCC_OscInitStruct.PLL.PLLN = 336;                  /* 1 MHz * 336 = 336 MHz VCO */
  RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV2;        /* 336 / 2     = 168 MHz */
  RCC_OscInitStruct.PLL.PLLQ = 7;                    /* 336 / 7     = 48 MHz */
  if(HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /* Select PLL as system clock source and configure the HCLK, PCLK1 and PCLK2 
     clocks dividers */
  RCC_ClkInitStruct.ClockType = (RCC_CLOCKTYPE_SYSCLK | RCC_CLOCKTYPE_HCLK | RCC_CLOCKTYPE_PCLK1 | RCC_CLOCKTYPE_PCLK2);
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;   /* HCLK  = 168 MHz */
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV4;    /* PCLK1 =  42 MHz */
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV2;    /* PCLK2 =  84 MHz */
  if(HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_5) != HAL_OK)
  {
    Error_Handler();
  }  
}

/**
  * @brief  This function is executed in case of error occurrence.
  * @param  None
  * @retval None
  */
void Error_Handler(void)
{
  /* 各驱动模块初始化失败时都会跳到这里，调试时在此下断点 */
  __disable_irq();
  while(1)
  {
  }
}

#ifdef  USE_FULL_ASSERT
/**
  * @brief  Reports the name of the source file and the source line number
  *         where the assert_param error has occurred.
  * @param  file: pointer to the source file name
  * @param  line: assert_param error line source number
  * @retval None
  */
void assert_failed(uint8_t* file, uint32_t line)
{ 
  /* User can add his own implementation to report the file name and line number,
     ex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */

  /* Infinite loop */
  while (1)
  {
  }
}
#endif

/**
  * @}
  */

/**
  * @}
  */
