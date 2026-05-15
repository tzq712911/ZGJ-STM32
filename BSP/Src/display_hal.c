//
// Created by 汤振迁 on 2026/4/23.
//
/******************************************************************************
 * display_hal.c - 显示抽象层实现（根据宏选择后端）
 ******************************************************************************/
#include "display_hal.h"
#include "system_config.h"
#include "lcdfont.h"
#include "cn_font.h"

#if defined(DISPLAY_ILI9341_FSMC)
    #include "ili9341_fsmc.h"
#elif defined(DISPLAY_ST7789_SPI)
    #include "st7789_spi.h"
#endif

Display_Driver_t *g_display = NULL;

// 查找中文字模
static const CnChar_t* find_cn_char(const uint8_t *utf8) {
    for (uint16_t i = 0; i < cn_font_24_count; i++) {
        if (cn_font_24[i].utf8[0] == utf8[0] &&
            cn_font_24[i].utf8[1] == utf8[1] &&
            cn_font_24[i].utf8[2] == utf8[2]) {
            return &cn_font_24[i];
            }
    }
    return NULL;
}
// 绘制一个中文字符（24x24，逐列式+顺向）
static void ui_draw_cn_char(uint16_t x, uint16_t y,
                            const CnChar_t *ch,
                            uint16_t color, uint16_t bg) {
    const uint8_t *dots = ch->data;
    for (uint8_t col = 0; col < 24; col++) {
        for (uint8_t row = 0; row < 24; row++) {
            uint8_t byte_idx = col * 3 + row / 8;
            uint8_t bit_idx  =  (row % 8);
            if (dots[byte_idx] & (1 << bit_idx)) {
                lcd_draw_pixel(x +  col, y + row, color);  // 关键：23-col
            } else {
                lcd_draw_pixel(x + col, y + row, bg);
            }
        }
    }
}

void display_hal_init(void) {
#if defined(DISPLAY_ILI9341_FSMC)
    g_display = &ili9341_fsmc_driver;
#elif defined(DISPLAY_ST7789_SPI)
    g_display = &st7789_spi_driver;
#endif

    if (g_display && g_display->init) {
        g_display->init();
    }
}
void ui_draw_char(uint16_t x, uint16_t y, char ch,
                  uint16_t color, uint16_t bg, uint8_t size)
{
    if (size == 1) size = 16;
    else if (size == 2) size = 24;

    if (ch < ' ' || ch > '~') return;
    uint8_t idx = ch - ' ';

    uint8_t w, h, bytes_per_col;
    const uint8_t *dots;

    if (size == 16) {
        dots = asc2_1608[idx];
        w = 8;  h = 16; bytes_per_col = 2;
    } else if (size == 24) {
        dots = asc2_2412[idx];
        w = 12; h = 24; bytes_per_col = 3;
    } else if (size == 12) {
        dots = asc2_1206[idx];
        w = 6;  h = 12; bytes_per_col = 2;
    } else {
        return;
    }

    // 逐列式 + 顺向：每列 bytes_per_col 个字节，从高位到低位
    for (uint8_t col = 0; col < w; col++) {
        for (uint8_t row = 0; row < h; row++) {
            uint8_t byte_idx = col * bytes_per_col + row / 8;
            uint8_t bit_idx  = 7 - (row % 8);   // 顺向 = MSB 在前
            if (dots[byte_idx] & (1 << bit_idx)) {
                lcd_draw_pixel(x + col, y + row, color);
            } else {
                lcd_draw_pixel(x + col, y + row, bg);
            }
        }
    }
}

// 画字符串
void ui_draw_string(uint16_t x, uint16_t y, const char *str,
                    uint16_t color, uint16_t bg, uint8_t size)
{
    if (size == 1) size = 16;
    else if (size == 2) size = 24;

    uint8_t char_w;
    if (size == 24)      char_w = 12;
    else if (size == 16) char_w = 8;
    else                 char_w = 6;

    const uint8_t *p = (const uint8_t *)str;
    while (*p) {
        if (*p >= 0xE0 && size == 24) {
            // UTF-8 中文（3字节），只在 size=24 时支持
            const CnChar_t *cn = find_cn_char(p);
            if (cn) {
                ui_draw_cn_char(x, y, cn, color, bg);
            }
            x += 24;  // 中文字符宽 24 像素
            p += 3;
        } else if (*p >= 0x80) {
            // 其他多字节 UTF-8，跳过
            if (*p >= 0xE0) p += 3;
            else if (*p >= 0xC0) p += 2;
            else p += 1;
        } else {
            // ASCII
            if (x + char_w > 240) { x = 0; y += size; }
            if (y + size > 320) break;
            ui_draw_char(x, y, (char)*p, color, bg, size);
            x += char_w;
            p += 1;
        }
    }
}
