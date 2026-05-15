//
// Created by 汤振迁 on 2026/4/23.
//

/******************************************************************************
 * tapping_fsm.h - 攻丝状态机
 ******************************************************************************/
#ifndef __TAPPING_FSM_H
#define __TAPPING_FSM_H

#include <stdint.h>
#include <stdbool.h>
#include "tap_params.h"

/* ---- 状态定义 ---- */
typedef enum {
    FSM_IDLE = 0,       // 空闲：等待触发
    FSM_TAP_INIT,       // 攻丝初始化：清零位置、设定参数
    FSM_TAPPING,        // 正转攻丝中
    FSM_PAUSE_TAP,      // 暂停（攻丝方向）
    FSM_RETRACT_INIT,   // 退刀初始化
    FSM_RETRACTING,     // 反转退刀中
    FSM_PAUSE_RET,      // 暂停（退刀方向）
    FSM_COMPLETE,       // 完成（退刀到位）
    FSM_ALARM,          // 报警（过流保护触发）
    FSM_ESTOP           // 急停
} FSM_State_e;

/* ---- 运行时信息（供 UI 显示）---- */
typedef struct {
    FSM_State_e state;
    uint8_t     tap_index;
    float       depth_mm;
    int32_t     target_pulses;      // 当前阶段目标脉冲
    int32_t     current_pulses;     // 当前位置脉冲
    uint16_t    protect_ma;         // 保护电流
    uint16_t    realtime_ma;        // 实时电流
    int16_t     realtime_rpm;       // 实时转速
    uint16_t    peak_current_ma;    // 峰值电流
    bool        is_retracting;      // 当前是否退刀方向
    uint32_t    elapsed_ms;         // 已用时间
    uint32_t    start_tick;         // 开始时间戳
    bool        screen_changed;     // 画面需要全屏重绘
    const char *alarm_msg;          // 报警信息
} FSM_RunInfo_t;

extern FSM_RunInfo_t fsm_info;

void fsm_init(void);
void fsm_update(void);             // 主循环中调用
FSM_State_e fsm_get_state(void);

#endif /* __TAPPING_FSM_H */

#ifndef ZGJ_TAPPING_FSM_H
#define ZGJ_TAPPING_FSM_H

#endif //ZGJ_TAPPING_FSM_H