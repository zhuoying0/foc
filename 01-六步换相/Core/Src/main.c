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
#include <stdio.h>
#include "main.h"
#include "drv_key.h"
#include "bsp_motor_pwm.h"
#include "sixstep.h"
#include "drv8303.h"
#include "bsp_lcd_port.h"
#include "drv_st7789.h"


/** @addtogroup STM32F4xx_HAL_Examples
  * @{
  */

/** @addtogroup Templates
  * @{
  */ 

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
  char     line[24];              /* 屏幕显示的格式化缓冲 */
  int      duty_pct, last_duty_pct = -1;
  uint32_t period_us, last_period_us = 0U;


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

  /* ---------- 初始化顺序：按键 -> 驱动芯片 -> PWM -> 换相 ---------- */
  key_init();          /* 五向开关 PE2~PE6 */
  st7789_init();       /* TFT 引脚 + 软件 SPI + ST7789 初始化，默认竖屏 135x240 */
  st7789_set_rotation(1);/* 横屏 240x135；装上后画面倒过来就改成 3 */
  st7789_fill(ST7789_BLACK);/* 清掉 GRAM 里的随机内容 */
  bsp_lcd_port_backlight(1);/* 点亮背光，参数在 while 里第一次刷新时才出现 */
  drv8303_init();      /* SPI3 + EN_GATE + nFAULT，初始化后保持关断 */
  bsp_motor_pwm_init();      /* TIM1 20 kHz 三相互补，三相悬空 */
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

  while (1)
  {
    /* 上 / 下：加速 / 减速（按住会重复触发） */
    if (key_check(KEY_UP, KEY_EVENT_DOWN) || key_check(KEY_UP, KEY_REPEAT)) {
      g_motor_duty += 0.05f;
      if (g_motor_duty > 0.50f) g_motor_duty = 0.50f;
      sixstep_set_duty(g_motor_duty);
    }
    if (key_check(KEY_DOWN, KEY_EVENT_DOWN) || key_check(KEY_DOWN, KEY_REPEAT)) {
      g_motor_duty -= 0.05f;
      if (g_motor_duty < 0.05f) g_motor_duty = 0.05f;
      sixstep_set_duty(g_motor_duty);
    }

    /* 左 / 右：反转 / 正转（运行中切换会先停一下） */
    if (key_check(KEY_LEFT, KEY_EVENT_DOWN)) {
      g_motor_dir = -1;
      sixstep_set_dir(-1);
    }
    if (key_check(KEY_RIGHT, KEY_EVENT_DOWN)) {
      g_motor_dir = 1;
      sixstep_set_dir(1);
    }

    /* 中键：启停 */
    if (key_check(KEY_CENTER, KEY_EVENT_DOWN)) {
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

    /* ---------- 刷新屏幕：值变了才重画 ----------
       软件 SPI 刷一行要几十毫秒，每圈无条件重画会明显闪，
       所以只比较取整后的值，变了才写对应的那一行。 */
    duty_pct = (int)(g_motor_duty * 100.0f + 0.5f);
    if (duty_pct != last_duty_pct) {
      snprintf(line, sizeof(line), "Duty: %d%%", duty_pct);
      st7789_draw_string(16U, 48U, line, ST7789_WHITE, ST7789_BLACK);
      last_duty_pct = duty_pct;
    }

    period_us = sixstep_get_period_us();
    if (period_us != last_period_us) {
      /* 拆成整数和小数两位打印，避开 %f —— 那会把整个浮点 printf 拖进来 */
      snprintf(line, sizeof(line), "Step: %u.%u ms",
               (unsigned)(period_us / 1000U),
               (unsigned)((period_us % 1000U) / 100U));
      st7789_draw_string(16U, 72U, line, ST7789_YELLOW, ST7789_BLACK);
      last_period_us = period_us;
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
