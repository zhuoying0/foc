#include "drv8303.h"

/**
 * @file    drv8303.c
 * @brief   DRV8303 栅极驱动器底层驱动（M0 通道）
 *
 * SPI 帧格式（16 bit）：
 *   bit15      : 1 = 读, 0 = 写
 *   bit14..11  : 寄存器地址
 *   bit10..0   : 数据
 */

#define DRV_CS_PORT     GPIOC
#define DRV_CS_PIN      GPIO_PIN_13

#define DRV_EN_PORT     GPIOB
#define DRV_EN_PIN      GPIO_PIN_12

#define DRV_FAULT_PORT  GPIOD
#define DRV_FAULT_PIN   GPIO_PIN_2

#define DRV_SPI_TIMEOUT 10U

static SPI_HandleTypeDef hspi1;

/**
 * @brief 一次 16 bit 全双工收发（CS 低有效）
 */
static uint16_t drv8303_xfer16(uint16_t tx)
{
    uint16_t rx = 0;

    HAL_GPIO_WritePin(DRV_CS_PORT, DRV_CS_PIN, GPIO_PIN_RESET);
    HAL_SPI_TransmitReceive(&hspi1, (uint8_t *)&tx, (uint8_t *)&rx, 1, DRV_SPI_TIMEOUT);
    HAL_GPIO_WritePin(DRV_CS_PORT, DRV_CS_PIN, GPIO_PIN_SET);

    return rx;
}

static void drv8303_gpio_init(void)
{
    GPIO_InitTypeDef gpio = {0};

    __HAL_RCC_GPIOA_CLK_ENABLE();
    __HAL_RCC_GPIOB_CLK_ENABLE();
    __HAL_RCC_GPIOC_CLK_ENABLE();
    __HAL_RCC_GPIOD_CLK_ENABLE();

    /* PC13 在备份域，先开备份域访问再配置 */
    __HAL_RCC_PWR_CLK_ENABLE();
    HAL_PWR_EnableBkUpAccess();

    /* SPI1：PC10 SCK / PC11 MISO / PC12 MOSI */
    gpio.Mode      = GPIO_MODE_AF_PP;
    gpio.Pull      = GPIO_NOPULL;
    gpio.Speed     = GPIO_SPEED_FREQ_HIGH;
    gpio.Alternate = GPIO_AF5_SPI1;
    gpio.Pin       = GPIO_PIN_10 | GPIO_PIN_11 | GPIO_PIN_12;
    HAL_GPIO_Init(GPIOA, &gpio);

    /* CS：默认拉高 */
    HAL_GPIO_WritePin(DRV_CS_PORT, DRV_CS_PIN, GPIO_PIN_SET);
    gpio.Mode  = GPIO_MODE_OUTPUT_PP;
    gpio.Pull  = GPIO_NOPULL;
    gpio.Speed = GPIO_SPEED_FREQ_LOW;
    gpio.Pin   = DRV_CS_PIN;
    HAL_GPIO_Init(DRV_CS_PORT, &gpio);

    /* EN_GATE：默认拉低（驱动器关闭） */
    HAL_GPIO_WritePin(DRV_EN_PORT, DRV_EN_PIN, GPIO_PIN_RESET);
    gpio.Pin = DRV_EN_PIN;
    HAL_GPIO_Init(DRV_EN_PORT, &gpio);

    /* nFAULT：开漏输出，板上已上拉，这里再开内部上拉兜底 */
    gpio.Mode = GPIO_MODE_INPUT;
    gpio.Pull = GPIO_PULLUP;
    gpio.Pin  = DRV_FAULT_PIN;
    HAL_GPIO_Init(DRV_FAULT_PORT, &gpio);
}

static void drv8303_spi_init(void)
{
    __HAL_RCC_SPI1_CLK_ENABLE();

    hspi1.Instance               = SPI1;
    hspi1.Init.Mode              = SPI_MODE_MASTER;
    hspi1.Init.Direction         = SPI_DIRECTION_2LINES;
    hspi1.Init.DataSize          = SPI_DATASIZE_16BIT;
    hspi1.Init.CLKPolarity       = SPI_POLARITY_LOW;    /* 空闲低 */
    hspi1.Init.CLKPhase          = SPI_PHASE_2EDGE;     /* 第二个边沿采样 -> SPI mode 1 */
    hspi1.Init.NSS               = SPI_NSS_SOFT;
    hspi1.Init.BaudRatePrescaler = SPI_BAUDRATEPRESCALER_32;  /* 84 MHz / 32 ≈ 2.6 MHz */
    hspi1.Init.FirstBit          = SPI_FIRSTBIT_MSB;
    hspi1.Init.TIMode            = SPI_TIMODE_DISABLE;
    hspi1.Init.CRCCalculation    = SPI_CRCCALCULATION_DISABLE;
    hspi1.Init.CRCPolynomial     = 7;

    if (HAL_SPI_Init(&hspi1) != HAL_OK) {
        Error_Handler();
    }
}

void drv8303_init(void)
{
    drv8303_gpio_init();
    drv8303_spi_init();

    /* 先关断，等上层决定何时上电 */
    drv8303_enable(0);
}

void drv8303_enable(uint8_t on)
{
    if (on) {
        HAL_GPIO_WritePin(DRV_EN_PORT, DRV_EN_PIN, GPIO_PIN_SET);
        /* 等内部电荷泵与自举电容建立，手册要求 > 1 ms */
        HAL_Delay(2);
    } else {
        HAL_GPIO_WritePin(DRV_EN_PORT, DRV_EN_PIN, GPIO_PIN_RESET);
    }
}

void drv8303_write_reg(uint8_t addr, uint16_t data)
{
    uint16_t frame = (uint16_t)(((addr & 0x0FU) << 11) | (data & 0x07FFU));
    (void)drv8303_xfer16(frame);
}

uint16_t drv8303_read_reg(uint8_t addr)
{
    uint16_t frame = (uint16_t)(0x8000U | ((addr & 0x0FU) << 11));
    return (uint16_t)(drv8303_xfer16(frame) & 0x07FFU);
}

uint16_t drv8303_read_status(void)
{
    return drv8303_read_reg(DRV8303_REG_STATUS1);
}

uint8_t drv8303_is_fault(void)
{
    return (HAL_GPIO_ReadPin(DRV_FAULT_PORT, DRV_FAULT_PIN) == GPIO_PIN_RESET) ? 1U : 0U;
}
