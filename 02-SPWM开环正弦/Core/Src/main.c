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
#include "vf.h"
#include "drv8303.h"
#include "bsp_lcd_port.h"
#include "drv_st7789.h"

/* 电机调试观察用 */
volatile uint32_t g_drv_status;   /* DRV8303 STATUS1，0 表示无故障 */
volatile uint8_t  g_motor_run;    /* 1 = 正在输出 */
volatile int8_t   g_motor_dir;    /* +1 正转 / -1 反转 */
volatile float    g_motor_mod;    /* 当前调制比 0~0.95 */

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
  char line[24];                  /* 屏幕显示的格式化缓冲 */
  int  tgt_hz,  last_tgt_hz  = -1;  /* 目标频率，整数 Hz */
  int  act_hz,  last_act_hz  = -1;  /* 实际频率，整数 Hz */
  int  mod_pct, last_mod_pct = -1;  /* 调制比，整数 % */
  int  run_flag, last_run    = -1;  /* 运行标志 */
  int  dir_now,  last_dir    = 0;   /* 当前方向 */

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

  /* ---------- 初始化顺序：按键 -> 屏幕 -> 驱动芯片 -> PWM -> V/F ---------- */
  key_init();               /* 五向开关 PE2~PE6 */
  st7789_init();            /* TFT 引脚 + 软件 SPI + ST7789 初始化，默认竖屏 135x240 */
  st7789_set_rotation(1);   /* 横屏 240x135；装上后画面倒过来就改成 3 */
  st7789_fill(ST7789_BLACK);/* 清掉 GRAM 里的随机内容 */
  bsp_lcd_port_backlight(1);/* 点亮背光 */

  drv8303_init();           /* SPI1 + EN_GATE + nFAULT，初始化后保持关断 */
  bsp_motor_pwm_init();     /* TIM1 20 kHz 三相互补，三相悬空 */
  vf_init();                /* TIM6 10 kHz 控制节拍，只配不启动 */

  /* 给 DRV8303 上电并读一次状态寄存器，确认 SPI 通路正常 */
  drv8303_enable(1);
  g_drv_status = drv8303_read_status();

  /* 默认参数：目标 10 Hz、正转、先不启动 */
  vf_set_target_hz(VF_F_START);
  vf_set_dir(1);
  g_motor_dir = 1;
  g_motor_run = 0;

  /* 标题行，只画一次 */
  st7789_draw_string(8U, 8U, "SPWM V/F", ST7789_WHITE, ST7789_BLACK);

  while (1)
  {
    /* ---------- 上 / 下：目标频率 ±2 Hz（按住会重复触发） ---------- */
    if (key_check(KEY_UP, KEY_EVENT_DOWN) || key_check(KEY_UP, KEY_REPEAT)) {
      vf_set_target_hz(vf_get_target_hz() + 2.0f);
    }
    if (key_check(KEY_DOWN, KEY_EVENT_DOWN) || key_check(KEY_DOWN, KEY_REPEAT)) {
      vf_set_target_hz(vf_get_target_hz() - 2.0f);
    }

    /* ---------- 左 / 右：反转 / 正转（运行中切换会平滑反向） ---------- */
    if (key_check(KEY_LEFT, KEY_EVENT_DOWN)) {
      vf_set_dir(-1);
      g_motor_dir = -1;
    }
    if (key_check(KEY_RIGHT, KEY_EVENT_DOWN)) {
      vf_set_dir(1);
      g_motor_dir = 1;
    }

    /* ---------- 中键：启停 ---------- */
    if (key_check(KEY_CENTER, KEY_EVENT_DOWN)) {
      if (g_motor_run) {
        vf_stop();
        g_motor_run = 0;
      } else {
        if (drv8303_is_fault()) {
          /* 有故障不允许启动，方便调试时抓现场 */
          g_drv_status = drv8303_read_status();
        } else {
          vf_start();
          g_motor_run = 1;
        }
      }
    }

    g_motor_mod = vf_get_modulation();

    /* ---------- 刷新屏幕：值变了才重画 ----------
       软件 SPI 刷一行要几十毫秒，每圈无条件重画会明显闪，
       所以只比较取整后的值，变了才写对应的那一行。
       注意：屏幕刷新只能放主循环，绝不能进 10 kHz 中断。 */
    tgt_hz = (int)(vf_get_target_hz() + 0.5f);
    if (tgt_hz != last_tgt_hz) {
      snprintf(line, sizeof(line), "Tgt: %3d Hz", tgt_hz);
      st7789_draw_string(8U, 32U, line, ST7789_WHITE, ST7789_BLACK);
      last_tgt_hz = tgt_hz;
    }

    act_hz = (int)(vf_get_hz() + 0.5f);
    if (act_hz != last_act_hz) {
      snprintf(line, sizeof(line), "Act: %3d Hz", act_hz);
      st7789_draw_string(8U, 56U, line, ST7789_YELLOW, ST7789_BLACK);
      last_act_hz = act_hz;
    }

    /* 调制比用整数百分比显示，避开 %f —— 那会把整个浮点 printf 拖进来 */
    mod_pct = (int)(vf_get_modulation() * 100.0f + 0.5f);
    if (mod_pct != last_mod_pct) {
      snprintf(line, sizeof(line), "M: %2d %%", mod_pct);
      st7789_draw_string(8U, 80U, line, ST7789_CYAN, ST7789_BLACK);
      last_mod_pct = mod_pct;
    }

    run_flag = (int)vf_is_running();
    dir_now  = (int)g_motor_dir;
    if (run_flag != last_run || (run_flag && dir_now != last_dir)) {
      if (run_flag) {
        snprintf(line, sizeof(line), "RUN %s", (dir_now > 0) ? "FWD" : "REV");
        st7789_draw_string(8U, 104U, line, ST7789_GREEN, ST7789_BLACK);
      } else {
        st7789_draw_string(8U, 104U, "STOP   ", ST7789_RED, ST7789_BLACK);
      }
      last_run = run_flag;
      last_dir = dir_now;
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
