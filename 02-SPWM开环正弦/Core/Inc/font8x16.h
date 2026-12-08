#ifndef __FONT8X16_H__
#define __FONT8X16_H__

#include <stdint.h>
#include <stddef.h>

/**
 * @file    font8x16.h
 * @brief   8x16 等宽点阵字库，ASCII 0x20 ~ 0x7E
 *
 * 点阵格式：每字符 16 字节，一字节一行，bit7 是最左列（高位在左）。
 * 例：'A' 的第 3 行是 0x18，展开就是 ...##...
 */

#define FONT8X16_W      8U                          /* 字符格宽（像素） */
#define FONT8X16_H      16U                         /* 字符格高（像素） */
#define FONT8X16_FIRST  0x20U                       /* 首个可打印字符 ' ' */
#define FONT8X16_LAST   0x7EU                       /* 末个可打印字符 '~' */
#define FONT8X16_COUNT  (FONT8X16_LAST - FONT8X16_FIRST + 1U)

/**
 * @brief  取一个字符的点阵数据
 * @param  c  字符（char 可能是 signed，内部先转 uint8_t 再判断）
 * @return 指向 16 字节点阵的指针；不可打印字符返回 NULL
 */
const uint8_t *font8x16_get(char c);

#endif // __FONT8X16_H__
