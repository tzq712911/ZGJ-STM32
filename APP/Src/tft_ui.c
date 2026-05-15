//
// Created by 汤振迁 on 2026/4/23.
//

#include "tft_ui.h"
/******************************************************************************
 * tft_ui.c - Part A: 基础绘图函数
 ******************************************************************************/
#include "display_hal.h"
#include "system_config.h"
#include "tap_params.h"
#include <stdio.h>
#include <string.h>
#include "zdt_protocol.h"

// 格式化浮点数为字符串（避免 %f 不支持的问题）
static void float_to_str(char *buf, float val, uint8_t decimals) {
    if (val < 0) {
        *buf++ = '-';
        val = -val;
    }
    int integer = (int)val;
    if (decimals == 0) {
        sprintf(buf, "%d", integer);
        return;
    }
    int scale = (decimals == 1) ? 10 : 100;
    int frac = (int)((val - integer) * scale + 0.5f);
    if (frac >= scale) {       // ← 关键：处理进位
        integer += 1;
        frac -= scale;
    }
    if (decimals == 1) {
        sprintf(buf, "%d.%d", integer, frac);
    } else {
        sprintf(buf, "%d.%02d", integer, frac);
    }
}
/* ---- 绘制进度条 ---- */
void ui_draw_progress_bar(uint16_t x, uint16_t y, uint16_t w, uint16_t h,
                          uint8_t percent, uint16_t fg, uint16_t bg) {
    if (percent > 100) percent = 100;
    uint16_t fill_w = (uint32_t)w * percent / 100;

    // 边框
    DISP_FILL_RECT(x, y, x + w - 1, y, COLOR_WHITE);              // 上
    DISP_FILL_RECT(x, y + h - 1, x + w - 1, y + h - 1, COLOR_WHITE); // 下
    DISP_FILL_RECT(x, y, x, y + h - 1, COLOR_WHITE);              // 左
    DISP_FILL_RECT(x + w - 1, y, x + w - 1, y + h - 1, COLOR_WHITE); // 右

    // 填充部分
    if (fill_w > 2) {
        DISP_FILL_RECT(x + 1, y + 1, x + fill_w - 1, y + h - 2, fg);
    }
    // 空白部分
    if (fill_w < w - 1) {
        DISP_FILL_RECT(x + fill_w, y + 1, x + w - 2, y + h - 2, bg);
    }
}

/* ---- 清屏 ---- */
void ui_clear(uint16_t color) {
    DISP_FILL_RECT(0, 0, DISP_WIDTH - 1, DISP_HEIGHT - 1, color);
}

/* ---- 初始化 ---- */
void ui_init(void) {
    ui_clear(COLOR_BG);
}

/* ---- 数值格式化工具 ---- */
static void format_float1(char *buf, float val) {
    int integer = (int)val;        // val = -0.5 → integer = 0
    int frac = (int)((val - integer) * 10.0f);  // frac = -5
    if (frac < 0) frac = -frac;   // frac = 5
    sprintf(buf, "%d.%d", integer, frac);  // 输出 "0.5" ← 丢失负号！
}

static void format_int(char *buf, int32_t val) {
    sprintf(buf, "%ld", (long)val);
}

/* ---- 局部清除一行（用背景色覆盖）---- */
static void clear_line(uint16_t x, uint16_t y, uint16_t w, uint8_t size) {
    uint16_t h = 16 * size;
    DISP_FILL_RECT(x, y, x + w - 1, y + h - 1, COLOR_BG);
}

/* ---- 绘制带标签的键值对 ---- */
static void draw_label_value(uint16_t y, const char *label, const char *value,
                             uint16_t label_color, uint16_t value_color,
                             uint8_t size) {
    ui_draw_string(4, y, label, label_color, COLOR_BG, size);
    // 值右对齐：从 x=120 开始
    ui_draw_string(120, y, value, value_color, COLOR_BG, size);
}

/* ---- 菜单项名称 ---- */
static const char *menu_item_names[MENU_ITEM_COUNT] = {
    "丝锥:",
    "深度:",
    "速度:",
    "保护:",
    "退速:",
};
/******************************************************************************
 * tft_ui.c - Part B: 空闲/菜单画面 + 运动画面
 ******************************************************************************/
// ---- 绘制底部提示 ----
static void draw_bottom_hint(MenuMode_e mode) {
    DISP_FILL_RECT(0, 286, DISP_WIDTH - 1, DISP_HEIGHT - 1, COLOR_BG);
    if (mode == MENU_MODE_BROWSE) {
        ui_draw_string(4, 290, "旋转:选择 按下:编辑", COLOR_DARKGRAY, COLOR_BG, 2);
    } else {
        ui_draw_string(4, 290, "旋转:调节 按下:确认", COLOR_GREEN, COLOR_BG, 2);
    }
}

// ---- 绘制单个菜单项 ----
static void draw_menu_item(MenuState_t *menu, TapConfig_t *cfg, uint8_t idx) {
    const TapDefault_t *def = &tap_defaults[cfg->tap_index];
    uint16_t y = 88 + idx * 36;
    bool is_cursor = (idx == (uint8_t)menu->cursor);
    bool is_editing = is_cursor && (menu->mode == MENU_MODE_EDIT);
    uint16_t label_fg = is_cursor ? COLOR_HIGHLIGHT : COLOR_LIGHTGRAY;
    uint16_t value_fg = is_editing ? COLOR_GREEN : (is_cursor ? COLOR_WHITE : COLOR_LIGHTGRAY);
    char buf[20];
    char tmp[12];
    // 清除整行
    clear_line(0, y, DISP_WIDTH, 2);
    // 光标
    if (is_cursor) {
        ui_draw_string(0, y, ">", COLOR_HIGHLIGHT, COLOR_BG, 2);
    }
    // 标签
    ui_draw_string(16, y, menu_item_names[idx], label_fg, COLOR_BG, 2);
    // 值
    switch ((MenuItem_e)idx) {
    case MENU_ITEM_TAP:
        sprintf(buf, "%s", def->name);
        break;
    case MENU_ITEM_DEPTH:
        float_to_str(tmp, cfg->depth_mm, 1);
        sprintf(buf, "%smm", tmp);
        break;
    case MENU_ITEM_SPEED:
        sprintf(buf, "%dRPM", cfg->speed_rpm);
        break;
    case MENU_ITEM_PROTECT:
        sprintf(buf, "%dmA", cfg->protect_ma);
        break;
    case MENU_ITEM_RETRACT:
        float_to_str(tmp, cfg->retract_ratio, 1);
        sprintf(buf, "X%s倍", tmp);
        break;
    default:
        buf[0] = '\0';
        break;
    }
    uint16_t val_x = 88;
    if (is_editing) {
        ui_draw_string(val_x, y, "[", COLOR_GREEN, COLOR_BG, 2);
        ui_draw_string(val_x + 16, y, buf, value_fg, COLOR_BG, 2);
        uint16_t end_x = val_x + 16 + strlen(buf) * 16;
        if (end_x <= DISP_WIDTH - 16) {
            ui_draw_string(end_x, y, "]", COLOR_GREEN, COLOR_BG, 2);
        }
    } else {
        ui_draw_string(val_x, y, buf, value_fg, COLOR_BG, 2);
    }
}
/* ---- 空闲/参数设置画面 ---- */
void ui_draw_idle_screen(MenuState_t *menu) {
    TapConfig_t *cfg = &menu->config;
    const TapDefault_t *def = &tap_defaults[cfg->tap_index];
    char buf[32];
    char tmp[12];

    // ========== 全屏重绘 ==========
    if (menu->full_redraw) {
        ui_clear(COLOR_BG);
        menu->full_redraw = false;

        DISP_FILL_RECT(0, 0, DISP_WIDTH - 1, 2, COLOR_CYAN);

        float_to_str(tmp, def->pitch_mm, 2);
        sprintf(buf, "%s X%smm", def->name, tmp);
        ui_draw_string(4, 8, buf, COLOR_CYAN, COLOR_BG, 2);

        float_to_str(tmp, cfg->depth_mm, 1);
        sprintf(buf, "D:%smm", tmp);
        ui_draw_string(4, 44, buf, COLOR_WHITE, COLOR_BG, 2);

        DISP_FILL_RECT(0, 78, DISP_WIDTH - 1, 79, COLOR_DARKGRAY);

        // 绘制所有菜单项
        for (uint8_t i = 0; i < MENU_ITEM_COUNT; i++) {
            draw_menu_item(menu, cfg, i);
        }

        DISP_FILL_RECT(0, 290, DISP_WIDTH - 1, 291, COLOR_DARKGRAY);
        draw_bottom_hint(menu->mode);

        menu->needs_redraw = false;
        return;
    }

    // ========== 局部刷新 ==========


    // ---- 局部刷新部分修改 ----
    if (menu->needs_redraw) {
        // 只有光标位置变化时才刷新两项
        if (menu->prev_cursor != menu->cursor) {
            draw_menu_item(menu, cfg, menu->prev_cursor);
            draw_menu_item(menu, cfg, menu->cursor);
        } else {
            // 编辑模式修改数值，只刷新当前项
            draw_menu_item(menu, cfg, menu->cursor);
        }

        // 编辑模式下更新标题栏同步更新标题栏的规格显示
        if (menu->mode == MENU_MODE_EDIT && menu->cursor == MENU_ITEM_TAP) {
            clear_line(4, 8, DISP_WIDTH - 8, 2);
            float_to_str(tmp, def->pitch_mm, 2);
            sprintf(buf, "%s x%s", def->name, tmp);
            ui_draw_string(4, 8, buf, COLOR_CYAN, COLOR_BG, 2);
        }

        // 深度变化时更新标题栏
        if (menu->mode == MENU_MODE_EDIT && menu->cursor == MENU_ITEM_DEPTH) {
            clear_line(4, 44, DISP_WIDTH - 8, 2);
            float_to_str(tmp, cfg->depth_mm, 1);
            sprintf(buf, "D:%smm", tmp);
            ui_draw_string(4, 44, buf, COLOR_WHITE, COLOR_BG, 2);
        }

        // 模式切换时更新底部提示
        static MenuMode_e last_mode = MENU_MODE_BROWSE;
        if (menu->mode != last_mode) {
            draw_bottom_hint(menu->mode);
            last_mode = menu->mode;
        }

        menu->needs_redraw = false;
    }
}


/* ---- 运动中画面 ---- */
void ui_draw_running_screen(FSM_RunInfo_t *info) {
    char buf[32];
    char tmp[12];
    static bool first_draw = true;

    if (first_draw || info->screen_changed) {
        ui_clear(COLOR_BG);
        first_draw = false;
        info->screen_changed = false;

        DISP_FILL_RECT(0, 0, DISP_WIDTH - 1, 2, COLOR_CYAN);
        float_to_str(tmp, info->depth_mm, 1);
        sprintf(buf, "%s D:%smm", tap_defaults[info->tap_index].name, tmp);
        ui_draw_string(4, 8, buf, COLOR_CYAN, COLOR_BG, 2);

        DISP_FILL_RECT(0, 44, DISP_WIDTH - 1, 45, COLOR_DARKGRAY);
    }

    // 进度条
    uint8_t percent = 0;
    if (info->target_pulses != 0) {
        int32_t abs_cur = info->current_pulses < 0 ? -info->current_pulses : info->current_pulses;
        int32_t abs_tgt = info->target_pulses < 0 ? -info->target_pulses : info->target_pulses;

        // 退刀时，进度 = 已退回的距离 / 总需退回距离
        if (info->is_retracting) {
            // 退刀目标是 0，进度 = (起始位置 - 当前位置) / 起始位置
            // 简化：进度 = 100 - (当前位置 / 攻丝深度 * 100)
            abs_tgt = info->target_pulses;  // 攻丝时的目标脉冲
            if (abs_tgt < 0) abs_tgt = -abs_tgt;
            if (abs_tgt > 0) {
                percent = 100 - (uint8_t)((uint32_t)abs_cur * 100 / abs_tgt);
            }
        } else {
            percent = (uint8_t)((uint32_t)abs_cur * 100 / abs_tgt);
        }

        // 限制范围
        if (percent > 100) percent = 100;
    }
    ui_draw_progress_bar(4, 54, DISP_WIDTH - 8, 24, percent, COLOR_GREEN, COLOR_DARKGRAY);
    sprintf(buf, "%3d%%", percent);
    ui_draw_string(100, 58, buf, COLOR_WHITE, COLOR_DARKGRAY, 1);

    // 方向
    clear_line(4, 90, DISP_WIDTH - 8, 2);
    if (info->is_retracting) {
        ui_draw_string(4, 90, "<< 退刀中", COLOR_ORANGE, COLOR_BG, 2);
    } else {
        ui_draw_string(4, 90, ">> 攻丝中", COLOR_GREEN, COLOR_BG, 2);
    }

    // 电流
    clear_line(4, 126, DISP_WIDTH - 8, 2);
    uint16_t cur_color = (info->realtime_ma > info->protect_ma) ? COLOR_ALARM : COLOR_WHITE;
    sprintf(buf, "电流:%d/%dmA", info->realtime_ma, info->protect_ma);
    ui_draw_string(4, 126, buf, cur_color, COLOR_BG, 2);

    // 位置
    clear_line(4, 162, DISP_WIDTH - 8, 2);
    sprintf(buf, "位置:%ld/%ld", (long)info->current_pulses, (long)info->target_pulses);
    ui_draw_string(4, 162, buf, COLOR_WHITE, COLOR_BG, 2);

    // 转速
    clear_line(4, 198, DISP_WIDTH - 8, 2);
    sprintf(buf, "转速:%dRPM", tap_motor_speed_to_rpm(info->realtime_rpm));
    ui_draw_string(4, 198, buf, COLOR_LIGHTGRAY, COLOR_BG, 2);

    // 底部状态
    DISP_FILL_RECT(0, 275, DISP_WIDTH - 1, 276, COLOR_DARKGRAY);
    DISP_FILL_RECT(0, 278, DISP_WIDTH - 1, DISP_HEIGHT - 1, COLOR_BG);
    ui_draw_string(4, 282, "扳机保持中...", COLOR_GREEN, COLOR_BG, 2);

    // 在 ui_draw_running_screen 中添加调试
    // // 显示接收缓冲区状态
    // extern ZDT_RxState_t zdt_rx;
    // sprintf(buf, "RxLen:%d Cpl:%d", zdt_rx.rx_len, zdt_rx.rx_complete);
    // ui_draw_string(4, 54, buf, COLOR_YELLOW, COLOR_BG, 1);

}

/******************************************************************************
 * tft_ui.c - Part C: 暂停 / 报警 / 完成画面
 ******************************************************************************/

/* ---- 暂停画面 ---- */
void ui_draw_pause_screen(FSM_RunInfo_t *info) {
    char buf[32];
    char tmp[12];
    static bool first_draw_pause = true;

    if (first_draw_pause || info->screen_changed) {
        ui_clear(COLOR_BG);
        first_draw_pause = false;
        info->screen_changed = false;

        DISP_FILL_RECT(0, 0, DISP_WIDTH - 1, 2, COLOR_YELLOW);
        float_to_str(tmp, info->depth_mm, 1);
        sprintf(buf, "%s D:%smm", tap_defaults[info->tap_index].name, tmp);
        ui_draw_string(4, 8, buf, COLOR_CYAN, COLOR_BG, 2);
        DISP_FILL_RECT(0, 44, DISP_WIDTH - 1, 45, COLOR_DARKGRAY);
    }

    // 进度条
    // 在 ui_draw_running_screen、ui_draw_pause_screen 等函数中

    uint8_t percent = 0;
    if (info->target_pulses != 0) {
        int32_t abs_cur = info->current_pulses < 0 ? -info->current_pulses : info->current_pulses;
        int32_t abs_tgt = info->target_pulses < 0 ? -info->target_pulses : info->target_pulses;

        // 退刀时，进度 = 已退回的距离 / 总需退回距离
        if (info->is_retracting) {
            // 退刀目标是 0，进度 = (起始位置 - 当前位置) / 起始位置
            // 简化：进度 = 100 - (当前位置 / 攻丝深度 * 100)
            abs_tgt = info->target_pulses;  // 攻丝时的目标脉冲
            if (abs_tgt < 0) abs_tgt = -abs_tgt;
            if (abs_tgt > 0) {
                percent = 100 - (uint8_t)((uint32_t)abs_cur * 100 / abs_tgt);
            }
        } else {
            percent = (uint8_t)((uint32_t)abs_cur * 100 / abs_tgt);
        }

        // 限制范围
        if (percent > 100) percent = 100;
    }
    ui_draw_progress_bar(4, 54, DISP_WIDTH - 8, 24, percent, COLOR_YELLOW, COLOR_DARKGRAY);
    sprintf(buf, "%3d%%", percent);
    ui_draw_string(100, 58, buf, COLOR_WHITE, COLOR_DARKGRAY, 1);

    // 方向
    clear_line(4, 90, DISP_WIDTH - 8, 2);
    if (info->is_retracting) {
        ui_draw_string(4, 90, "<< 退刀中", COLOR_ORANGE, COLOR_BG, 2);
    } else {
        ui_draw_string(4, 90, ">> 攻丝中", COLOR_GREEN, COLOR_BG, 2);
    }

    // 电流
    clear_line(4, 126, DISP_WIDTH - 8, 2);
    sprintf(buf, "电流:%d/%dmA", info->realtime_ma, info->protect_ma);
    ui_draw_string(4, 126, buf, COLOR_WHITE, COLOR_BG, 2);

    // 位置
    clear_line(4, 162, DISP_WIDTH - 8, 2);
    sprintf(buf, "位置:%ld/%ld", (long)info->current_pulses, (long)info->target_pulses);
    ui_draw_string(4, 162, buf, COLOR_WHITE, COLOR_BG, 2);

    // 暂停提示
    DISP_FILL_RECT(0, 200, DISP_WIDTH - 1, 201, COLOR_DARKGRAY);
    ui_draw_string(60, 210, "已暂停", COLOR_YELLOW, COLOR_BG, 2);

    // 操作提示 - 改用 size=2
    DISP_FILL_RECT(0, 250, DISP_WIDTH - 1, 251, COLOR_DARKGRAY);
    DISP_FILL_RECT(0, 253, DISP_WIDTH - 1, DISP_HEIGHT - 1, COLOR_BG);

    if (info->is_retracting) {
        ui_draw_string(4, 260, "扳机:退刀", COLOR_ORANGE, COLOR_BG, 2);
        ui_draw_string(4, 292, "按钮:切攻丝", COLOR_LIGHTGRAY, COLOR_BG, 2);
    } else {
        ui_draw_string(4, 260, "扳机:继续", COLOR_GREEN, COLOR_BG, 2);
        ui_draw_string(4, 292, "按钮:切退刀", COLOR_LIGHTGRAY, COLOR_BG, 2);
    }
}

/* ---- 报警画面 ---- */
void ui_draw_alarm_screen(FSM_RunInfo_t *info, const char *msg) {
    char buf[32];

    // 全屏红色警告背景（只画一次）
    static bool alarm_drawn = false;
    if (!alarm_drawn || info->screen_changed) {
        ui_clear(COLOR_BG);
        alarm_drawn = true;
        info->screen_changed = false;

        // 顶部红色警告条
        DISP_FILL_RECT(0, 0, DISP_WIDTH - 1, 50, COLOR_ALARM);
        ui_draw_string(20, 10, "!! 报警 !!", COLOR_WHITE, COLOR_ALARM, 2);
    }

    // 报警信息
    clear_line(4, 60, DISP_WIDTH - 8, 2);
    ui_draw_string(4, 60, msg, COLOR_ALARM, COLOR_BG, 2);

    // 丝锥信息
    char pitch_str[8];
    float_to_str(pitch_str, tap_defaults[info->tap_index].pitch_mm, 2);
    sprintf(buf, "%s x%s", tap_defaults[info->tap_index].name, pitch_str);
    ui_draw_string(4, 100, buf, COLOR_WHITE, COLOR_BG, 2);

    // 电流超限显示（闪烁效果由主循环控制调用频率）
    clear_line(4, 140, DISP_WIDTH - 8, 2);
    sprintf(buf, "I:%d > %dmA", info->realtime_ma, info->protect_ma);
    uint16_t cur_color = (HAL_GetTick() % 500 < 250) ? COLOR_ALARM : COLOR_YELLOW;
    ui_draw_string(4, 140, buf, cur_color, COLOR_BG, 2);

    // 位置
    clear_line(4, 180, DISP_WIDTH - 8, 1);
    sprintf(buf, "P: %ld/%ld", (long)info->current_pulses, (long)info->target_pulses);
    ui_draw_string(4, 180, buf, COLOR_WHITE, COLOR_BG, 1);

    // 方向已自动切换为退刀
    clear_line(4, 200, DISP_WIDTH - 8, 2);
    ui_draw_string(4, 200, "Dir: << Retract", COLOR_ORANGE, COLOR_BG, 2);

    // 操作提示
    DISP_FILL_RECT(0, 275, DISP_WIDTH - 1, 276, COLOR_ALARM);
    DISP_FILL_RECT(0, 278, DISP_WIDTH - 1, DISP_HEIGHT - 1, COLOR_BG);
    ui_draw_string(4, 282, "Trig:Retract", COLOR_ORANGE, COLOR_BG, 1);
    ui_draw_string(4, 298, "E-Stop:Full Stop", COLOR_ALARM, COLOR_BG, 1);
}

/* ---- 完成画面 ---- */
void ui_draw_complete_screen(FSM_RunInfo_t *info) {
    char buf[32];

    static bool complete_drawn = false;
    if (!complete_drawn || info->screen_changed) {
        ui_clear(COLOR_BG);
        complete_drawn = true;
        info->screen_changed = false;

        // 顶部绿色完成条
        DISP_FILL_RECT(0, 0, DISP_WIDTH - 1, 50, COLOR_OK);
        ui_draw_string(24, 10, "完成!", COLOR_WHITE, COLOR_OK, 2);
    }

    // 丝锥信息
    char depth_str[8];
    float_to_str(depth_str, info->depth_mm, 1);
    sprintf(buf, "%s D:%smm", tap_defaults[info->tap_index].name, depth_str);
    ui_draw_string(4, 64, buf, COLOR_CYAN, COLOR_BG, 2);

    // 进度条 100%
    ui_draw_progress_bar(4, 100, DISP_WIDTH - 8, 24, 100, COLOR_OK, COLOR_DARKGRAY);
    ui_draw_string(96, 104, "100%", COLOR_WHITE, COLOR_DARKGRAY, 1);

    // 用时
    clear_line(4, 140, DISP_WIDTH - 8, 2);
    uint32_t elapsed_ms = info->elapsed_ms;
    if (elapsed_ms < 10000) {
        sprintf(buf, "用时: %ld.%lds",
                (long)(elapsed_ms / 1000),
                (long)((elapsed_ms % 1000) / 100));
    } else {
        sprintf(buf, "用时: %lds", (long)(elapsed_ms / 1000));
    }
    ui_draw_string(4, 140, buf, COLOR_WHITE, COLOR_BG, 2);

    // 最大电流
    clear_line(4, 180, DISP_WIDTH - 8, 1);
    sprintf(buf, "峰值: %dmA / %dmA", info->peak_current_ma, info->protect_ma);
    ui_draw_string(4, 180, buf, COLOR_LIGHTGRAY, COLOR_BG, 2);

    // 操作提示
    DISP_FILL_RECT(0, 275, DISP_WIDTH - 1, 276, COLOR_DARKGRAY);
    DISP_FILL_RECT(0, 278, DISP_WIDTH - 1, DISP_HEIGHT - 1, COLOR_BG);
    ui_draw_string(4, 282, "旋钮：调节参数", COLOR_LIGHTGRAY, COLOR_BG, 2);
    ui_draw_string(4, 298, "按下:继续加工", COLOR_GREEN, COLOR_BG, 2);
}

/* ---- 重置静态标志（切换画面时调用）---- */
void ui_reset_screen_flags(void) {
    // 通过 screen_changed 标志触发各画面的全屏重绘
    // 在 FSM 切换状态时设置 info->screen_changed = true 即可
}