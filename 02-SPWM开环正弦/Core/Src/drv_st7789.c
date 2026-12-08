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

/* ---------- 文字 ---------- */
void st7789_draw_char(uint16_t x, uint16_t y, char c, uint16_t fg, uint16_t bg)
{
    uint16_t line[FONT8X16_W];
    const uint8_t *glyph;
    uint16_t row, col, rows, bits;

    if ((x >= s_w) || (y >= s_h)) { return; }
    if (((uint32_t)x + FONT8X16_W) > s_w) { return; }   /* 右边放不下整个字符就不画 */

    rows = (uint16_t)(s_h - y);
    if (rows > FONT8X16_H) { rows = FONT8X16_H; }

    glyph = font8x16_get(c);
    if (glyph == NULL) { glyph = font8x16_get('?'); }   /* 不可打印字符画问号 */

    st7789_start_window(x, y, FONT8X16_W, rows);
    for (row = 0U; row < rows; row++) {
        bits = glyph[row];
        for (col = 0U; col < FONT8X16_W; col++) {
            line[col] = ((bits & (0x80U >> col)) != 0U) ? fg : bg;
        }
        st7789_write_pixels(line, FONT8X16_W);
    }
    st7789_end_window();
}

void st7789_draw_string(uint16_t x, uint16_t y, const char *s, uint16_t fg, uint16_t bg)
{
    uint16_t line[FONT8X16_W];
    const uint8_t *glyph;
    uint16_t len, maxlen, i, row, col, rows, bits;

    if ((s == NULL) || (x >= s_w) || (y >= s_h)) { return; }

    /* 先按剩余宽度截断：窗口宽度一旦被 start_window 裁掉，
       后续写入的像素就会错位换行，所以宁可不画那几个字。 */
    maxlen = (uint16_t)((s_w - x) / FONT8X16_W);
    len = 0U;
    while ((s[len] != '\0') && (len < maxlen)) { len++; }
    if (len == 0U) { return; }

    rows = (uint16_t)(s_h - y);
    if (rows > FONT8X16_H) { rows = FONT8X16_H; }

    /* 整串开一个窗口，按行优先写：第 0 行写满 len*8 个像素后再写第 1 行，
       所以外层是 row、内层是字符，不能反过来。 */
    st7789_start_window(x, y, (uint16_t)(len * FONT8X16_W), rows);
    for (row = 0U; row < rows; row++) {
        for (i = 0U; i < len; i++) {
            glyph = font8x16_get(s[i]);
            if (glyph == NULL) { glyph = font8x16_get('?'); }
            bits = glyph[row];
            for (col = 0U; col < FONT8X16_W; col++) {
                line[col] = ((bits & (0x80U >> col)) != 0U) ? fg : bg;
            }
            st7789_write_pixels(line, FONT8X16_W);
        }
    }
    st7789_end_window();
}

/* ---------- 自检图案 ---------- */
void st7789_test_pattern(void)
{
    /* 最后一条刻意用灰不用黑：黑条贴黑底看不出边界，少一条就分不清是
       没画上还是画错了。八条按色相排，相邻两条差异明显。 */
    static const uint16_t bars[8] = {
        ST7789_RED, ST7789_GREEN, ST7789_BLUE, ST7789_CYAN,
        ST7789_MAGENTA, ST7789_YELLOW, ST7789_WHITE, ST7789_GRAY
    };
    uint16_t w  = (uint16_t)s_w;
    uint16_t h  = (uint16_t)s_h;
    uint16_t bw = (uint16_t)(w / 8U);            /* 每条彩条宽度 */
    uint16_t y0 = (uint16_t)((h - 48U) / 2U);    /* 彩条区顶端，垂直居中 */
    uint16_t x, cx, i;

    /* 1. 全屏黑：清掉上电后 GRAM 里的随机内容，同时验证全屏填充通路 */
    st7789_fill(ST7789_BLACK);

    /* 2. 贴边 1px 白框：偏移量若多了少了，这里会缺边或整幅跑偏 */
    st7789_fill_rect(0U, 0U, w, 1U, ST7789_WHITE);                          /* 上 */
    st7789_fill_rect(0U, (uint16_t)(h - 1U), w, 1U, ST7789_WHITE);          /* 下 */
    st7789_fill_rect(0U, 0U, 1U, h, ST7789_WHITE);                          /* 左 */
    st7789_fill_rect((uint16_t)(w - 1U), 0U, 1U, h, ST7789_WHITE);          /* 右 */

    /* 3. 四角定位块：方向错了四种颜色会串位，比如左上出现绿色就是 X 镜像 */
    st7789_fill_rect(2U, 2U, 20U, 20U, ST7789_RED);                                    /* 左上 */
    st7789_fill_rect((uint16_t)(w - 22U), 2U, 20U, 20U, ST7789_GREEN);                  /* 右上 */
    st7789_fill_rect(2U, (uint16_t)(h - 22U), 20U, 20U, ST7789_BLUE);                   /* 左下 */
    st7789_fill_rect((uint16_t)(w - 22U), (uint16_t)(h - 22U), 20U, 20U, ST7789_WHITE); /* 右下 */

    /* 4. 中央 8 条彩条：R/G/B 通道接反或 gamma 离谱都藏不住 */
    x = 0U;
    for (i = 0U; i < 8U; i++) {
        cx = (i == 7U) ? (uint16_t)(w - x) : bw;    /* 最后一条吃掉除不尽的余数 */
        st7789_fill_rect(x, y0, cx, 48U, bars[i]);
        x = (uint16_t)(x + cx);
    }

    /* 5. 三条 1px 横线：y 方向行对齐若差 1 像素，线会断、会变粗或粘在一起 */
    st7789_fill_rect(30U, 20U, (uint16_t)(w - 60U), 1U, ST7789_RED);
    st7789_fill_rect(30U, 23U, (uint16_t)(w - 60U), 1U, ST7789_GREEN);
    st7789_fill_rect(30U, 26U, (uint16_t)(w - 60U), 1U, ST7789_BLUE);

    /* 6. 底部 1px 竖条纹：x 方向位时序错（多打或少打一个时钟）会让条纹宽窄不均 */
    for (x = 0U; x < w; x = (uint16_t)(x + 2U)) {
        st7789_fill_rect(x, (uint16_t)(h - 44U), 1U, 16U, ST7789_WHITE);
    }
}
