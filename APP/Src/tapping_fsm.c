/******************************************************************************
 * tapping_fsm.c - 攻丝状态机（修正版）
 ******************************************************************************/
#include "tapping_fsm.h"       // [FIX] 删除重复 include
#include "zdt_protocol.h"
#include "button.h"
#include "encoder.h"
#include "menu.h"
#include "system_config.h"
#include "tap_params.h"
#include <string.h>

FSM_RunInfo_t fsm_info = {0};

static FSM_State_e state = FSM_IDLE;
static uint32_t state_enter_tick = 0;
static uint32_t last_poll_tick = 0;
// [FIX] 删除未使用的 last_heartbeat_tick、ret_pulses

// 攻丝参数（进入运动时从 menu 拷贝）
static TapConfig_t  run_cfg;
static uint32_t     tap_angle = 0;      // [FIX] 攻丝目标角度（0.1°单位）

/* ---- 切换状态 ---- */
static void change_state(FSM_State_e new_state) {
    state = new_state;
    state_enter_tick = HAL_GetTick();
    fsm_info.state = new_state;
    fsm_info.screen_changed = true;
}

/* ---- 状态轮询（兼心跳）---- */
static void poll_motor_status(void) {
    uint32_t now = HAL_GetTick();
    if ((now - last_poll_tick) >= STATUS_POLL_INTERVAL_MS) {
        last_poll_tick = now;
        zdt_read_status();  // [4][6]
    }
}

/* ---- 更新运行信息 ---- */
static void update_run_info(void) {
    if (zdt_status.valid) {
        fsm_info.realtime_ma  = zdt_status.phase_current;
        fsm_info.realtime_rpm = zdt_status.realtime_speed;
        fsm_info.current_pulses = zdt_status.target_position; // [FIX] 使用正确字段

        if (zdt_status.phase_current > fsm_info.peak_current_ma) {
            fsm_info.peak_current_ma = zdt_status.phase_current;
        }
    }
    fsm_info.elapsed_ms = HAL_GetTick() - fsm_info.start_tick;
    fsm_info.target_pulses = (int32_t)tap_angle; // [FIX] 始终保持目标角度
}

/* ---- 检查过流保护 ---- */
static bool check_overcurrent(void) {
    if (!zdt_status.valid) return false;
    return (zdt_status.phase_current > run_cfg.protect_ma);
}

/* ---- 检查电机是否到位 ---- */
static bool check_motor_arrived(void) {
    if (zdt_rx.position_reached) {
        zdt_rx.position_reached = false;  // 清除标志
        return true;
    }
    // 方法2：速度为0 且 持续一段时间
    bool speed_ok = (zdt_status.realtime_speed == 0);
    bool time_ok = (HAL_GetTick() - state_enter_tick) > 800;

    return (speed_ok && time_ok);
}

/* ---- 发送攻丝方向运动命令（封装）---- */
// [FIX] 统一封装，替代所有 zdt_send_position 调用
static void send_tap_move(uint8_t dir, uint32_t angle, uint16_t speed_rpm) {
    uint16_t speed = speed_rpm * 10;  // 转换为 0.1RPM 单位
    uint16_t accel = 500;
    uint16_t decel = 500;

    zdt_send_trapezoid_position(
        dir,
        accel,
        decel,
        speed,
        angle,
        0x00,   // 相对上一目标位置
        0x00,   // 立即执行
        run_cfg.protect_ma
    );
}

/* ---- IDLE 状态 ---- */
static void state_idle(void) {
    if (estop_is_active()) {
        change_state(FSM_ESTOP);
        return;
    }

    if (trigger_just_pressed()) {
        run_cfg = menu_state.config;
        const TapDefault_t *def = &tap_defaults[run_cfg.tap_index];

        // [FIX] 计算目标角度（0.1°单位）
        float turns = run_cfg.depth_mm / def->pitch_mm;
        tap_angle = (uint32_t)(turns * 3600.0f);

        // 初始化运行信息
        fsm_info.tap_index       = run_cfg.tap_index;
        fsm_info.depth_mm        = run_cfg.depth_mm;
        fsm_info.target_pulses   = (int32_t)tap_angle;
        fsm_info.current_pulses  = 0;
        fsm_info.protect_ma      = run_cfg.protect_ma;
        fsm_info.realtime_ma     = 0;
        fsm_info.realtime_rpm    = 0;
        fsm_info.peak_current_ma = 0;
        fsm_info.is_retracting   = false;
        fsm_info.start_tick      = HAL_GetTick();
        fsm_info.elapsed_ms      = 0;
        fsm_info.alarm_msg       = NULL;

        menu_set_locked(true);
        change_state(FSM_TAP_INIT);
    }
}

/* ---- TAP_INIT：攻丝初始化 ---- */
static void state_tap_init(void) {
    static uint8_t step = 0;

    if (step == 0) {
        zdt_clear_position();
        step = 1;
        state_enter_tick = HAL_GetTick(); // [FIX] 重置计时，等待清零完成
        return;
    }

    if (step == 1) {
        // [FIX] 等待清零命令被处理（至少50ms）
        if ((HAL_GetTick() - state_enter_tick) < 50) return;

        // CW 正转攻丝 [1]
        send_tap_move(0x00, tap_angle, run_cfg.speed_rpm);

        step = 0;
        change_state(FSM_TAPPING);
    }
}

/* ---- TAPPING：正转攻丝中 ---- */
static void state_tapping(void) {
    poll_motor_status();
    zdt_parse_response();
    update_run_info();

    if (estop_is_active()) {
        zdt_send_stop();
        change_state(FSM_ESTOP);
        return;
    }

    if (check_overcurrent()) {
        zdt_send_stop();
        fsm_info.alarm_msg = "Overcurrent!";
        fsm_info.is_retracting = true;
        change_state(FSM_ALARM);
        return;
    }

        // 死人开关：松开触发 → 暂停
    if (!trigger_is_held()) {
            zdt_send_stop();
            HAL_Delay(10);       // [FIX] 等待命令发送完成
            zdt_send_stop();     // [FIX] 再发一次确保
            change_state(FSM_PAUSE_TAP);
            return;
     }
    if (check_motor_arrived()) {
        fsm_info.is_retracting = true;
        change_state(FSM_RETRACT_INIT);
    }
}

/* ---- PAUSE_TAP：攻丝方向暂停 ---- */
static void state_pause_tap(void) {
    poll_motor_status();
    zdt_parse_response();
    update_run_info();

    if (estop_is_active()) {
        change_state(FSM_ESTOP);
        return;
    }

    // 按下编码器 → 切换退刀方向
    if (encoder_btn_pressed()) {
        fsm_info.is_retracting = true;
        change_state(FSM_PAUSE_RET);
        return;
    }

    // 重新按住触发 → 继续攻丝
    if (trigger_is_held()) {
        // [FIX] 计算剩余角度，用梯形命令继续
        int32_t remaining = (int32_t)tap_angle - fsm_info.current_pulses;
        if (remaining > 100) {  // [FIX] 至少剩余10°才继续
            send_tap_move(0x00, (uint32_t)remaining, run_cfg.speed_rpm);
            change_state(FSM_TAPPING);
        } else {
            fsm_info.is_retracting = true;
            change_state(FSM_RETRACT_INIT);
        }
    }
}

/* ---- RETRACT_INIT：退刀初始化 ---- */
static void state_retract_init(void) {
    // [FIX] 退刀角度 = 当前实际位置（退回到零点）
    uint32_t ret_angle = tap_angle;  // 退回相同角度
    uint16_t ret_speed = (uint16_t)(run_cfg.speed_rpm * run_cfg.retract_ratio);

    // CCW 反转退刀 [1]
    send_tap_move(0x01, ret_angle, ret_speed);

    fsm_info.is_retracting = true;
    change_state(FSM_RETRACTING);
}

/* ---- RETRACTING：反转退刀中 ---- */
static void state_retracting(void) {
    poll_motor_status();
    zdt_parse_response();
    update_run_info();

    if (estop_is_active()) {
        zdt_send_stop();
        change_state(FSM_ESTOP);
        return;
    }

    if (!trigger_is_held()) {
        zdt_send_stop();
        change_state(FSM_PAUSE_RET);
        return;
    }

    // [FIX] 退刀到位：速度为0即可，不需要检查位置
    if (check_motor_arrived()) {
        change_state(FSM_COMPLETE);
    }
}

/* ---- PAUSE_RET：退刀方向暂停 ---- */
// [FIX] 删除重复的 encoder_btn_pressed / trigger_is_held 检查
static void state_pause_ret(void) {
    poll_motor_status();
    zdt_parse_response();
    update_run_info();

    if (estop_is_active()) {
        change_state(FSM_ESTOP);
        return;
    }

    // 按下编码器 → 切换回攻丝方向
    if (encoder_btn_pressed()) {
        fsm_info.is_retracting = false;
        change_state(FSM_PAUSE_TAP);
        return;
    }

    // 按住触发 → 继续退刀
    if (trigger_is_held()) {
        // [FIX] 计算剩余退刀角度
        int32_t pos = fsm_info.current_pulses;
        if (pos < 0) pos = -pos;

        if (pos < 100) {  // 位置接近零点（<10°），视为完成
            change_state(FSM_COMPLETE);
        } else {
            // 从当前位置退回零点
            uint16_t ret_speed = (uint16_t)(run_cfg.speed_rpm * run_cfg.retract_ratio);
            send_tap_move(0x01, (uint32_t)pos, ret_speed);
            change_state(FSM_RETRACTING);
        }
    }
}

/* ---- ALARM：报警状态 ---- */
static void state_alarm(void) {
    poll_motor_status();
    zdt_parse_response();
    update_run_info();

    if (estop_is_active()) {
        change_state(FSM_ESTOP);
        return;
    }

    if (trigger_is_held()) {
        change_state(FSM_RETRACT_INIT);
    }
}

/* ---- COMPLETE：攻丝完成 ---- */
static void state_complete(void) {
    menu_set_locked(false);

    int8_t delta = encoder_get_delta();
    if (delta != 0 || encoder_btn_pressed()) {
        menu_state.full_redraw = true;
        change_state(FSM_IDLE);
        return;
    }

    if (trigger_just_pressed()){

        menu_state.full_redraw = true;
        change_state(FSM_IDLE);
    }
}

/* ---- ESTOP：急停状态 ---- */
static void state_estop(void) {
    static uint32_t last_stop_tick = 0;
    if ((HAL_GetTick() - last_stop_tick) > 500) {
        zdt_send_stop();
        last_stop_tick = HAL_GetTick();
    }

    HAL_GPIO_TogglePin(LED_PORT, LED_PIN);

    if (!estop_is_active()) {
        static uint32_t release_tick = 0;
        if (release_tick == 0) {
            release_tick = HAL_GetTick();
        }
        if ((HAL_GetTick() - release_tick) > 1000) {
            release_tick = 0;
            menu_set_locked(false);
            menu_state.full_redraw = true;
            change_state(FSM_IDLE);
        }
    }
}

/* ---- 初始化 ---- */
void fsm_init(void) {
    state = FSM_IDLE;
    memset(&fsm_info, 0, sizeof(fsm_info));
    fsm_info.state = FSM_IDLE;
    fsm_info.screen_changed = true;
}

/* ---- 主更新函数 ---- */
void fsm_update(void) {
    zdt_parse_response();

    switch (state) {
    case FSM_IDLE:          state_idle();           break;
    case FSM_TAP_INIT:      state_tap_init();       break;
    case FSM_TAPPING:       state_tapping();        break;
    case FSM_PAUSE_TAP:     state_pause_tap();      break;
    case FSM_RETRACT_INIT:  state_retract_init();   break;
    case FSM_RETRACTING:    state_retracting();     break;
    case FSM_PAUSE_RET:     state_pause_ret();      break;
    case FSM_COMPLETE:      state_complete();        break;
    case FSM_ALARM:         state_alarm();          break;
    case FSM_ESTOP:         state_estop();          break;
    }
}

FSM_State_e fsm_get_state(void) {
    return state;
}