//
// Created by 汤振迁 on 2026/4/23.
//

/******************************************************************************
 * button.h - 触发按钮（死人开关）+ 急停按钮
 ******************************************************************************/
#ifndef __BUTTON_H
#define __BUTTON_H

#include <stdbool.h>

void button_init(void);
void button_update(void);             // 主循环中调用

bool trigger_is_held(void);           // 触发按钮是否按住
bool trigger_just_pressed(void);      // 触发按钮刚按下（单次）
bool trigger_just_released(void);     // 触发按钮刚松开（单次）

bool estop_is_active(void);           // 急停是否激活（常闭，断开=激活）

#endif /* __BUTTON_H */

#ifndef ZGJ_BUTTON_H
#define ZGJ_BUTTON_H

#endif //ZGJ_BUTTON_H