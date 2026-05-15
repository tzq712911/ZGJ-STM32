//
// Created by 汤振迁 on 2026/4/23.
//

/******************************************************************************
 * ili9341_fsmc.h - ILI9341 FSMC 16位并口驱动
 ******************************************************************************/
#ifndef __ILI9341_FSMC_H
#define __ILI9341_FSMC_H

#include "display_hal.h"

extern Display_Driver_t ili9341_fsmc_driver;

void ili9341_fsmc_init(void);
void ili9341_fsmc_write_cmd(uint16_t cmd);
void ili9341_fsmc_write_data(uint16_t data);
void ili9341_fsmc_set_window(uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2);
void ili9341_fsmc_fill_rect(uint16_t x1, uint16_t y1,
                            uint16_t x2, uint16_t y2, uint16_t color);
void ili9341_fsmc_draw_pixel(uint16_t x, uint16_t y, uint16_t color);
void ili9341_fsmc_backlight(uint8_t on);
void lcd_draw_pixel(uint16_t x, uint16_t y, uint16_t color);
void lcd_fill(uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2, uint16_t color);
void lcd_set_cursor(uint16_t x, uint16_t y);

#endif /* __ILI9341_FSMC_H */

#ifndef ZGJ_ILI9341_FSMC_H
#define ZGJ_ILI9341_FSMC_H

#endif //ZGJ_ILI9341_FSMC_H