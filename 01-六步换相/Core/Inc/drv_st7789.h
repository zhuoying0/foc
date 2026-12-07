#ifndef __DRV_ST7789_H__
#define __DRV_ST7789_H__

#include "bsp_lcd_port.h"
#include "font8x16.h"

/**
 * @file    drv_st7789.h
 * @brief   ST7789 命令层：命令/数据收发、初始化序列、显示窗口、填充
 *
 * 分工：
 *   bsp_lcd_port.c    只管 PE9~PE15 的电平和软件 SPI 位操作（lcd_spi_tx8）
 *   drv_st7789.c      管 ST7789 的寄存器协议：发什么命令、发什么参数、什么时候发
 *   上层（UI / 绘图） 只需要 set_window + write_pixels + fill
 *
 * 面板：1.14" IPS，135x240，GRAM 240x320，所以要加偏移把 135x240 的窗口
 *       摆到 GRAM 中间（x+52 / y+40，旋转后偏移互换）。
 */

/* ---------- 常用命令 ---------- */
#define ST7789_CMD_SWRESET   0x01U   /* 软复位 */
#define ST7789_CMD_SLPOUT    0x11U   /* 退出睡眠 */
#define ST7789_CMD_NORON     0x13U   /* 普通显示模式 */
#define ST7789_CMD_INVOFF    0x20U   /* 颜色不反相 */
#define ST7789_CMD_INVON     0x21U   /* 颜色反相（IPS 屏一般要开） */
#define ST7789_CMD_DISPOFF   0x28U   /* 关显示 */
#define ST7789_CMD_DISPON    0x29U   /* 开显示 */
#define ST7789_CMD_CASET     0x2AU   /* 列地址设置 */
#define ST7789_CMD_RASET     0x2BU   /* 行地址设置 */
#define ST7789_CMD_RAMWR     0x2CU   /* 写显存 */
#define ST7789_CMD_MADCTL    0x36U   /* 扫描方向 / RGB 顺序 */
#define ST7789_CMD_COLMOD    0x3AU   /* 像素格式 */

/* ---------- 面板参数 ---------- */
#define ST7789_PANEL_W       135U
#define ST7789_PANEL_H       240U

/* ---------- 颜色（RGB565） ---------- */
#define ST7789_BLACK         0x0000U
#define ST7789_WHITE         0xFFFFU
#define ST7789_RED           0xF800U
#define ST7789_GREEN         0x07E0U
#define ST7789_BLUE          0x001FU
#define ST7789_YELLOW        0xFFE0U
#define ST7789_CYAN          0x07FFU
#define ST7789_MAGENTA       0xF81FU
#define ST7789_GRAY          0x8410U

/** @brief 24 bit RGB 转 RGB565 */
#define ST7789_RGB565(r, g, b) \
    ((uint16_t)((((uint16_t)(r) & 0xF8U) << 8) | (((uint16_t)(g) & 0xFCU) << 3) | (((uint16_t)(b)) >> 3)))

/* ---------- 初始化 ---------- */
/** @brief 复位 + 完整初始化序列（默认竖屏 135x240），结束后开显示，背光仍灭 */
void st7789_init(void);

/* ---------- 方向 ---------- */
/** @brief 旋转 0~3（0=竖屏正装），内部会重发 MADCTL 并切换宽高与偏移 */
void st7789_set_rotation(uint8_t r);

/** @brief 当前逻辑宽/高（随旋转变化） */
uint16_t st7789_width(void);
uint16_t st7789_height(void);

/* ---------- 显示控制 ---------- */
void st7789_display_on(void);
void st7789_display_off(void);
/** @brief 颜色反相开关：IPS 屏通常开（1），普通 TN 屏通常关 */
void st7789_invert(uint8_t on);

/* ---------- 显存写入 ---------- */
/**
 * @brief 开一个矩形写窗口并把写指针定位到左上角
 * @note  调用后 CS 保持低电平，必须紧跟 write_pixels/write_color 再 end_window，
 *        这样一整块数据是一次连续传输，不用每字节重新拉片选。
 *        越界（x/y 超出、w/h 为 0）时直接返回，不发任何命令，后续写入自然被丢弃。
 */
void st7789_start_window(uint16_t x, uint16_t y, uint16_t w, uint16_t h);

/** @brief 在已开的窗口里连续写像素（RGB565，高字节在前） */
void st7789_write_pixels(const uint16_t *buf, uint32_t n);

/** @brief 在已开的窗口里连续写同一个颜色 n 次 */
void st7789_write_color(uint16_t color, uint32_t n);

/** @brief 关闭窗口，释放片选 */
void st7789_end_window(void);

/* ---------- 便捷绘图（内部自己开关窗口） ---------- */
/** @brief 全屏填色 */
void st7789_fill(uint16_t color);

/** @brief 矩形填充 */
void st7789_fill_rect(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color);

/** @brief 单点写色（越界自动丢弃） */
void st7789_draw_pixel(uint16_t x, uint16_t y, uint16_t color);

/* ---------- 文字（8x16 点阵，见 font8x16.h） ---------- */
/**
 * @brief 在 (x,y) 画一个字符，左上角对齐，占用 8x16 格
 * @param fg 笔画颜色
 * @param bg 字格内的背景色，用来覆盖底下的旧内容
 * @note  右边放不下整个字符时直接不画；下方放不下时只画可见的那几行，
 *        这样不会因为窗口被裁而让后续像素写到错误位置。
 */
void st7789_draw_char(uint16_t x, uint16_t y, char c, uint16_t fg, uint16_t bg);

/**
 * @brief 画一串字符，整串只开一次窗口、拉一次片选
 * @param fg 笔画颜色
 * @param bg 字格内的背景色
 * @note  超出右边界的部分自动截断，不会写出屏幕；字符串里的换行符不做处理。
 */
void st7789_draw_string(uint16_t x, uint16_t y, const char *s, uint16_t fg, uint16_t bg);

/* ---------- 自检 ---------- */
/**
 * @brief 画一张自检图案，用肉眼一次判断接线与初始化是否正常
 *
 * 图案各部分对应能查出的问题：
 *   贴边 1px 白框    GRAM 偏移（52/40）错了会缺边，或整幅偏出可视区
 *   四角定位块       左上红 / 右上绿 / 左下蓝 / 右下白，方向错位一眼可辨
 *   中央 8 条彩条    R/G/B 通道接反、gamma 离谱都会表现为颜色不对
 *   三条 1px 横线    y 方向单像素精度，行对齐差 1 像素就会断线或变粗
 *   底部 1px 竖条纹  x 方向单像素精度，位时序错会变成宽窄不均
 *
 * @note 按当前旋转方向绘制，宽高自动适配，旋转后可直接重画。
 */
void st7789_test_pattern(void);

#endif // __DRV_ST7789_H__
