/******************************************************************************
 * tap_params.c - 丝锥参数表实现（修正版）
 ******************************************************************************/
#include "tap_params.h"
#include "system_config.h"

/* 12 种标准粗牙丝锥默认参数（铝合金） */
const TapDefault_t tap_defaults[TAP_COUNT] = {
    /*  name   pitch   max_depth  speed  protect  retract */
    { "M1",    0.25f,  3.5f,      800,   300,     1.5f },
    { "M1.2",  0.25f,  4.2f,      750,   400,     1.5f },
    { "M1.4",  0.30f,  4.9f,      700,   500,     1.5f },
    { "M1.6",  0.35f,  5.6f,      650,   600,     1.5f },
    { "M2",    0.40f,  7.0f,      550,   800,     1.5f },
    { "M2.5",  0.45f,  8.75f,     450,   1000,    1.5f },
    { "M3",    0.50f,  10.5f,     400,   1300,    2.0f },
    { "M4",    0.70f,  14.0f,     300,   1800,    2.0f },
    { "M5",    0.80f,  15.0f,     250,   2200,    2.0f },
    { "M6",    1.00f,  15.0f,     200,   2600,    2.0f },
    { "M8",    1.25f,  15.0f,     150,   3200,    1.5f },
    { "M10",   1.50f,  15.0f,     100,   3800,    1.5f },
};

/* 加载默认参数 */
void tap_params_load_default(TapConfig_t *cfg, uint8_t index) {
    if (index >= TAP_COUNT) index = 0;

    cfg->tap_index     = index;
    cfg->depth_mm      = tap_defaults[index].max_depth_mm;      // [FIX] 正确成员名
    cfg->speed_rpm     = tap_defaults[index].default_speed;     // [FIX] 正确成员名
    cfg->protect_ma    = tap_defaults[index].protect_ma;
    cfg->retract_ratio = tap_defaults[index].retract_ratio;
}

/* 深度(mm) → 电机目标角度（0.1°单位，X固件）[2] */
uint32_t tap_depth_to_angle(float depth_mm, float pitch_mm) {
    if (depth_mm <= 0.0f || pitch_mm <= 0.0f) return 0;

    float turns = depth_mm / pitch_mm;
    float motor_turns = turns * (float)GEAR_RATIO;
    float angle_01deg = motor_turns * 3600.0f;

    if (angle_01deg > 4294000000.0f) return 4294000000u;

    return (uint32_t)(angle_01deg + 0.5f);
}

/* 兼容旧接口 */
int32_t tap_calc_pulses(float depth_mm, float pitch_mm) {
    return (int32_t)tap_depth_to_angle(depth_mm, pitch_mm);
}

/* 用户设定转速(RPM) → 电机命令值（0.1RPM单位）[2] */
uint16_t tap_get_motor_speed(uint16_t output_rpm) {
    uint32_t speed_01rpm = (uint32_t)output_rpm * GEAR_RATIO * 10u;

    if (speed_01rpm > MOTOR_SPEED_MAX_01RPM) {
        speed_01rpm = MOTOR_SPEED_MAX_01RPM;
    }

    return (uint16_t)speed_01rpm;
}

/* 退刀速度（0.1RPM单位）*/
uint16_t tap_get_retract_speed(uint16_t output_rpm, float ratio) {
    if (ratio <= 0.0f) ratio = 1.0f;
    if (ratio > 3.0f)  ratio = 3.0f;

    float speed_f = (float)output_rpm * ratio * (float)GEAR_RATIO * 10.0f;

    uint32_t speed_01rpm = (uint32_t)(speed_f + 0.5f);
    if (speed_01rpm > MOTOR_SPEED_MAX_01RPM) {
        speed_01rpm = MOTOR_SPEED_MAX_01RPM;
    }

    return (uint16_t)speed_01rpm;
}

/* 电机返回值(0.1RPM) → 显示用RPM */
int16_t tap_motor_speed_to_rpm(int16_t speed_01rpm) {
    return speed_01rpm / 10;
}

/* 电机返回值(0.1°) → 显示用角度 */
float tap_motor_angle_to_deg(int32_t angle_01deg) {
    return (float)angle_01deg / 10.0f;
}

/* 保护电流钳位 [4] */
uint16_t tap_clamp_protect_ma(uint16_t ma) {
    if (ma < MOTOR_CURRENT_MIN_MA) return MOTOR_CURRENT_MIN_MA;
    if (ma > MOTOR_CURRENT_MAX_MA) return MOTOR_CURRENT_MAX_MA;
    return ma;
}