//
// Created by 汤振迁 on 2026/4/23.
//

/******************************************************************************
 * display_hal.h - 显示硬件抽象层
 ******************************************************************************/
#ifndef __DISPLAY_HAL_H
#define __DISPLAY_HAL_H

#include <stdint.h>

typedef struct {
    void     (*init)(void);
    void     (*write_cmd)(uint16_t cmd);
    void     (*write_data)(uint16_t data);
    void     (*set_window)(uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2);
    void     (*fill_rect)(uint16_t x1, uint16_t y1,
                          uint16_t x2, uint16_t y2, uint16_t color);
    void     (*draw_pixel)(uint16_t x, uint16_t y, uint16_t color);
    void     (*backlight)(uint8_t on);
    uint16_t width;
    uint16_t height;
} Display_Driver_t;

// 全局显示驱动指针
extern Display_Driver_t *g_display;

// 初始化显示（根据 system_config.h 宏选择后端）
void display_hal_init(void);

// 便捷宏
#define DISP_WIDTH      (g_display->width)
#define DISP_HEIGHT     (g_display->height)
#define DISP_FILL_RECT  g_display->fill_rect
#define DISP_SET_WINDOW g_display->set_window
#define DISP_WRITE_DATA g_display->write_data
#define DISP_DRAW_PIXEL g_display->draw_pixel

#endif /* __DISPLAY_HAL_H */

void ui_draw_char(uint16_t x, uint16_t y, char ch,
                  uint16_t color, uint16_t bg, uint8_t size);
void ui_draw_string(uint16_t x, uint16_t y, const char *str,
                    uint16_t color, uint16_t bg, uint8_t size);

#ifndef ZGJ_DISPLAY_HAL_H
#define ZGJ_DISPLAY_HAL_H

//
// class display_hal
// {
// };
//

#endif //ZGJ_DISPLAY_HAL_H