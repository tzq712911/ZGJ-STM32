//
// Created by 汤振迁 on 2026/4/23.
//

/******************************************************************************
 * menu.h - 菜单交互逻辑（浏览/编辑两级模式）
 ******************************************************************************/
#ifndef __MENU_H
#define __MENU_H

#include "tap_params.h"
#include <stdint.h>
#include <stdbool.h>

/* ---- 菜单项索引 ---- */
typedef enum {
    MENU_ITEM_TAP = 0,      // 规格
    MENU_ITEM_DEPTH,         // 深度
    MENU_ITEM_SPEED,         // 转速
    MENU_ITEM_PROTECT,       // 保护电流
    MENU_ITEM_RETRACT,       // 退刀倍率
    MENU_ITEM_COUNT          // 总数 = 5
} MenuItem_e;

/* ---- 菜单模式 ---- */
typedef enum {
    MENU_MODE_BROWSE,        // 浏览模式：旋转切换菜单项
    MENU_MODE_EDIT           // 编辑模式：旋转改变参数值
} MenuMode_e;

/* ---- 菜单状态 ---- */
typedef struct {
    MenuMode_e  mode;
    MenuItem_e  cursor;          // 当前光标位置
    MenuItem_e  prev_cursor;       //上一次光标位置
    TapConfig_t config;          // 当前参数（运行时可调）
    bool        config_changed;  // 参数是否有变化（需要保存）
    bool        needs_redraw;    // UI 是否需要重绘
    MenuItem_e  dirty_item;      // 哪个菜单项需要重绘（局部刷新）
    bool        full_redraw;     // 是否需要全屏重绘
} MenuState_t;

extern MenuState_t menu_state;

void menu_init(TapConfig_t *initial_cfg);
void menu_update(int8_t enc_delta, bool enc_pressed);
void menu_set_locked(bool locked);   // 运动中锁定菜单
bool menu_is_locked(void);

#endif /* __MENU_H */

#ifndef ZGJ_MENU_H
#define ZGJ_MENU_H

#endif //ZGJ_MENU_H