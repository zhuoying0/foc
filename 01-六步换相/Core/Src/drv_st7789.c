#include "drv_st7789.h"

/**
 * @file    drv_st7789.c
 * @brief   ST7789 命令层
 *
 * 传输模型：
 *   CS 低 -> DC=0 发命令 -> DC=1 发参数... -> CS 高
 *   一整块像素数据只在开头拉一次 CS、发一次 RAMWR，中间不再切片选。
 *
 * 窗口与偏移：
 *   GRAM 是 240x320，面板只有 135x240，所以 CASET/RASET 要加偏移，
 *   把可视区摆到 GRAM 中间。偏移随旋转变化，见 s_rot 表。
 */

/* ---------- 旋转表：MADCTL + 逻辑宽高 + GRAM 偏移 ---------- */
typedef struct {
    uint8_t  madctl;
    uint16_t w;
    uint16_t h;
    uint8_t  xoff;
    uint8_t  yoff;
} st7789_rot_t;

static const st7789_rot_t s_rot[4] = {
    /* madctl  w    h    xoff yoff */
    {  0x00U, 135U, 240U, 52U, 40U },   /* 0 竖屏（正装）      */
    {  0x60U, 240U, 135U, 40U, 53U },   /* 1 横屏（MV|MX）     */
    {  0xC0U, 135U, 240U, 53U, 40U },   /* 2 竖屏倒置（MX|MY） */
    {  0xA0U, 240U, 135U, 40U, 52U },   /* 3 横屏反向（MV|MY） */
};

static uint8_t  s_w    = 135U;
static uint8_t  s_h    = 240U;
static uint8_t  s_xoff = 52U;
static uint8_t  s_yoff = 40U;

/* ---------- 底层：命令 / 数据 ---------- */
static void st7789_cmd(uint8_t cmd)
{
    lcd_dc_cmd();
    lcd_spi_tx8(cmd);
}

static void st7789_data(uint8_t dat)
{
    lcd_dc_data();
    lcd_spi_tx8(dat);
}

static void st7789_data16(uint16_t dat)
{
    lcd_dc_data();
    lcd_spi_tx16(dat);
}

/* ---------- 初始化 ---------- */
void st7789_init(void)
{
    static const uint8_t gamma_p[14] = {
        0xD0, 0x04, 0x0D, 0x11, 0x13, 0x2B, 0x3F, 0x54, 0x4C, 0x18, 0x0D, 0x0B, 0x1F, 0x23
    };
    static const uint8_t gamma_n[14] = {
        0xD0, 0x04, 0x0C, 0x11, 0x13, 0x2C, 0x3F, 0x44, 0x51, 0x2F, 0x1F, 0x1F, 0x20, 0x23
    };
    uint8_t i;

    bsp_lcd_port_init();      /* 引脚 + 软件 SPI（幂等，重复调用无害） */
    bsp_lcd_port_reset();     /* RES 低 10 ms -> 高，再等 120 ms */

    /* 软复位：寄存器全部回默认值，比只拉 RES 更彻底 */
    lcd_cs_low();
    st7789_cmd(ST7789_CMD_SWRESET);
    lcd_cs_high();
    HAL_Delay(150);

    lcd_cs_low();
    st7789_cmd(ST7789_CMD_SLPOUT);      /* 退出睡眠 */
    lcd_cs_high();
    HAL_Delay(120);

    lcd_cs_low();

    /* 像素格式与扫描方向 */
    st7789_cmd(ST7789_CMD_COLMOD);
    st7789_data(0x55U);                 /* 65K 色，16 bit/pixel（RGB565） */
    st7789_cmd(ST7789_CMD_MADCTL);
    st7789_data(s_rot[0].madctl);       /* 竖屏 */

    /* 前后肩（porch）时序 */
    st7789_cmd(0xB2U);
    st7789_data(0x0CU); st7789_data(0x0CU); st7789_data(0x00U);
    st7789_data(0x33U); st7789_data(0x33U);

    /* 栅极电压 */
    st7789_cmd(0xB7U);
    st7789_data(0x35U);

    /* VCOM */
    st7789_cmd(0xBBU);
    st7789_data(0x19U);

    /* LCM 控制 */
    st7789_cmd(0xC0U);
    st7789_data(0x2CU);

    /* VDV / VRH 命令使能 + 电压值 */
    st7789_cmd(0xC2U);
    st7789_data(0x01U);
    st7789_cmd(0xC3U);
    st7789_data(0x12U);
    st7789_cmd(0xC4U);
    st7789_data(0x20U);

    /* 帧率：0x0F ≈ 60 Hz */
    st7789_cmd(0xC6U);
    st7789_data(0x0FU);

    /* 电源控制 */
    st7789_cmd(0xD0U);
    st7789_data(0xA4U); st7789_data(0xA1U);

    /* 正 / 负极性 gamma */
    st7789_cmd(0xE0U);
    for (i = 0; i < 14U; i++) { st7789_data(gamma_p[i]); }
    st7789_cmd(0xE1U);
    for (i = 0; i < 14U; i++) { st7789_data(gamma_n[i]); }

    /* IPS 面板必须开反相，否则颜色像负片；普通 TN 屏把这行换成 INVOFF */
    st7789_cmd(ST7789_CMD_INVON);
    st7789_cmd(ST7789_CMD_NORON);       /* 普通显示模式（非局部刷新） */

    lcd_cs_high();
    HAL_Delay(10);

    lcd_cs_low();
    st7789_cmd(ST7789_CMD_DISPON);
    lcd_cs_high();
    HAL_Delay(20);
}

/* ---------- 方向 ---------- */
void st7789_set_rotation(uint8_t r)
{
    r &= 0x03U;
    s_w    = (uint8_t)s_rot[r].w;
    s_h    = (uint8_t)s_rot[r].h;
    s_xoff = s_rot[r].xoff;
    s_yoff = s_rot[r].yoff;

    lcd_cs_low();
    st7789_cmd(ST7789_CMD_MADCTL);
    st7789_data(s_rot[r].madctl);
    lcd_cs_high();
}

uint16_t st7789_width(void)  { return (uint16_t)s_w; }
uint16_t st7789_height(void) { return (uint16_t)s_h; }

/* ---------- 显示控制 ---------- */
void st7789_display_on(void)
{
    lcd_cs_low();
    st7789_cmd(ST7789_CMD_DISPON);
    lcd_cs_high();
    HAL_Delay(20);
}

void st7789_display_off(void)
{
    lcd_cs_low();
    st7789_cmd(ST7789_CMD_DISPOFF);
    lcd_cs_high();
    HAL_Delay(20);
}

void st7789_invert(uint8_t on)
{
    lcd_cs_low();
    st7789_cmd(on ? ST7789_CMD_INVON : ST7789_CMD_INVOFF);
    lcd_cs_high();
}

/* ---------- 显存写入 ---------- */
void st7789_start_window(uint16_t x, uint16_t y, uint16_t w, uint16_t h)
{
    uint16_t x0, x1, y0, y1;

    if ((x >= s_w) || (y >= s_h) || (w == 0U) || (h == 0U)) { return; }
    if (((uint32_t)x + w) > s_w) { w = (uint16_t)(s_w - x); }
    if (((uint32_t)y + h) > s_h) { h = (uint16_t)(s_h - y); }

    x0 = (uint16_t)(x + s_xoff);
    y0 = (uint16_t)(y + s_yoff);
    x1 = (uint16_t)(x + w - 1U + s_xoff);
    y1 = (uint16_t)(y + h - 1U + s_yoff);

    lcd_cs_low();

    st7789_cmd(ST7789_CMD_CASET);
    st7789_data16(x0);
    st7789_data16(x1);

    st7789_cmd(ST7789_CMD_RASET);
    st7789_data16(y0);
    st7789_data16(y1);

    st7789_cmd(ST7789_CMD_RAMWR);
    lcd_dc_data();      /* 之后连续发的一律是像素数据，DC 不用再来回切 */
}

void st7789_write_pixels(const uint16_t *buf, uint32_t n)
{
    if ((buf == NULL) || (n == 0U)) { return; }
    lcd_dc_data();
    while (n-- > 0U) {
        lcd_spi_tx16(*buf);
        buf++;
    }
}

void st7789_write_color(uint16_t color, uint32_t n)
{
    uint8_t hi = (uint8_t)(color >> 8);
    uint8_t lo = (uint8_t)(color & 0xFFU);

    lcd_dc_data();
    while (n-- > 0U) {
        lcd_spi_tx8(hi);
        lcd_spi_tx8(lo);
    }
}

void st7789_end_window(void)
{
    lcd_cs_high();
}

/* ---------- 便捷绘图 ---------- */
void st7789_fill_rect(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color)
{
    if ((x >= s_w) || (y >= s_h) || (w == 0U) || (h == 0U)) { return; }
    if (((uint32_t)x + w) > s_w) { w = (uint16_t)(s_w - x); }
    if (((uint32_t)y + h) > s_h) { h = (uint16_t)(s_h - y); }

    st7789_start_window(x, y, w, h);
    st7789_write_color(color, (uint32_t)w * (uint32_t)h);
    st7789_end_window();
}

void st7789_fill(uint16_t color)
{
    st7789_fill_rect(0U, 0U, s_w, s_h, color);
}

void st7789_draw_pixel(uint16_t x, uint16_t y, uint16_t color)
{
    if ((x >= s_w) || (y >= s_h)) { return; }

    st7789_start_window(x, y, 1U, 1U);
    st7789_write_color(color, 1U);
    st7789_end_window();
}
