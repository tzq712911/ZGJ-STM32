//
// Created by 汤振迁 on 2026/4/23.
//

/******************************************************************************
 * tft_ui.h - 屏幕 UI 绘制层
 ******************************************************************************/
#ifndef __TFT_UI_H
#define __TFT_UI_H

#include "menu.h"
#include "tapping_fsm.h"
#include <stdint.h>

void ui_init(void);
void ui_draw_idle_screen(MenuState_t *menu);
void ui_draw_running_screen(FSM_RunInfo_t *info);
void ui_draw_pause_screen(FSM_RunInfo_t *info);
void ui_draw_alarm_screen(FSM_RunInfo_t *info, const char *msg);
void ui_draw_complete_screen(FSM_RunInfo_t *info);
void ui_clear(uint16_t color);

// 基础绘图
void ui_draw_string(uint16_t x, uint16_t y, const char *str,
                    uint16_t fg, uint16_t bg, uint8_t size);
void ui_draw_progress_bar(uint16_t x, uint16_t y, uint16_t w, uint16_t h,
                          uint8_t percent, uint16_t fg, uint16_t bg);

#endif /* __TFT_UI_H */


#ifndef ZGJ_TFT_UI_H
#define ZGJ_TFT_UI_H

#endif