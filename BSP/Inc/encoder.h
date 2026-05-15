//
// Created by 汤振迁 on 2026/4/23.
//

/******************************************************************************
 * encoder.h - EC11 旋转编码器（TIM4 硬件编码器模式 + 按键）
 ******************************************************************************/
#ifndef __ENCODER_H
#define __ENCODER_H

#include <stdint.h>
#include <stdbool.h>

void    encoder_init(void);
void    encoder_update(void);          // 主循环中调用
int8_t  encoder_get_delta(void);       // 获取旋转增量（正=顺时针，负=逆时针）
bool    encoder_btn_pressed(void);     // 按键是否刚按下（单次触发）
bool    encoder_btn_held(void);        // 按键是否持续按住

#endif /* __ENCODER_H */

#ifndef ZGJ_ENCODER_H
#define ZGJ_ENCODER_H

#endif //ZGJ_ENCODER_H