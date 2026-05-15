//
// Created by 汤振迁 on 2026/4/23.
//

#include "menu.h"
/******************************************************************************
 * menu.c - 菜单交互逻辑实现
 ******************************************************************************/
#include "flash_storage.h"

MenuState_t menu_state;
static bool locked = false;

/* ---- 参数步进定义 ---- */
#define DEPTH_STEP      0.5f
#define DEPTH_MIN       0.5f
#define SPEED_STEP      10
#define SPEED_MIN       10
#define PROTECT_STEP    50
#define PROTECT_MIN     100
#define PROTECT_MAX     4000
#define RETRACT_STEP    0.5f
#define RETRACT_MIN     1.0f
#define RETRACT_MAX     3.0f

void menu_init(TapConfig_t *initial_cfg) {
    menu_state.mode           = MENU_MODE_BROWSE;
    menu_state.cursor         = MENU_ITEM_TAP;
    menu_state.prev_cursor    = MENU_ITEM_TAP;  // 新增
    menu_state.config         = *initial_cfg;
    menu_state.config_changed = false;
    menu_state.needs_redraw   = true;
    menu_state.full_redraw    = true;
}

void menu_set_locked(bool lock) {
    locked = lock;
}

bool menu_is_locked(void) {
    return locked;
}

/* ---- 浏览模式：旋转切换菜单项 ---- */
static void browse_rotate(int8_t delta) {
    int8_t cur = (int8_t)menu_state.cursor;
    menu_state.prev_cursor = menu_state.cursor;
    cur += delta;
    if (cur < 0) cur = MENU_ITEM_COUNT - 1;
    if (cur >= MENU_ITEM_COUNT) cur = 0;


    menu_state.cursor      = (MenuItem_e)cur;
    menu_state.needs_redraw = true;
}

/* ---- 编辑模式：旋转改变参数值 ---- */
static void edit_rotate(int8_t delta) {
    TapConfig_t *cfg = &menu_state.config;
    const TapDefault_t *def = &tap_defaults[cfg->tap_index];

    switch (menu_state.cursor) {
    case MENU_ITEM_TAP: {
        int8_t idx = (int8_t)cfg->tap_index + delta;
        if (idx < 0) idx = TAP_COUNT - 1;
        if (idx >= TAP_COUNT) idx = 0;
        // 切换规格时重置所有参数为默认值
        tap_params_load_default(cfg, (uint8_t)idx);
        break;
    }
    case MENU_ITEM_DEPTH: {
        float d = cfg->depth_mm + delta * DEPTH_STEP;
        if (d < DEPTH_MIN) d = DEPTH_MIN;
        if (d > def->max_depth_mm) d = def->max_depth_mm;
        cfg->depth_mm = d;
        break;
    }
    case MENU_ITEM_SPEED: {
        int16_t s = (int16_t)cfg->speed_rpm + delta * SPEED_STEP;
        if (s < SPEED_MIN) s = SPEED_MIN;
        if (s > (int16_t)def->default_speed * 2) s = def->default_speed * 2;
        cfg->speed_rpm = (uint16_t)s;
        break;
    }
    case MENU_ITEM_PROTECT: {
        int16_t p = (int16_t)cfg->protect_ma + delta * PROTECT_STEP;
        if (p < PROTECT_MIN) p = PROTECT_MIN;
        if (p > PROTECT_MAX) p = PROTECT_MAX;
        cfg->protect_ma = (uint16_t)p;
        break;
    }
    case MENU_ITEM_RETRACT: {
        float r = cfg->retract_ratio + delta * RETRACT_STEP;
        if (r < RETRACT_MIN) r = RETRACT_MIN;
        if (r > RETRACT_MAX) r = RETRACT_MAX;
        cfg->retract_ratio = r;
        break;
    }
    default:
        break;
    }

    menu_state.prev_cursor = menu_state.cursor;
    menu_state.needs_redraw = true;
    menu_state.config_changed = true;
}

void menu_update(int8_t enc_delta, bool enc_pressed) {
    if (locked) return;

    // 旋转处理
    if (enc_delta != 0) {
        if (menu_state.mode == MENU_MODE_BROWSE) {
            browse_rotate(enc_delta);
        } else {
            edit_rotate(enc_delta);
        }
    }

    // 按键处理
    if (enc_pressed) {
        if (menu_state.mode == MENU_MODE_BROWSE) {
            // 进入编辑模式
            menu_state.mode = MENU_MODE_EDIT;
            menu_state.needs_redraw = true;
        } else {
            // 确认参数，返回浏览模式

            // 丝锥规格变化会影响所有参数，需要整页刷新
            if (menu_state.cursor == MENU_ITEM_TAP && menu_state.config_changed) {
                menu_state.full_redraw = true;
            }

            menu_state.mode = MENU_MODE_BROWSE;
            menu_state.needs_redraw = true;

            // 参数有变化则保存到 Flash
            if (menu_state.config_changed) {
                flash_storage_save(&menu_state.config);
                menu_state.config_changed = false;
            }
        }
    }
}