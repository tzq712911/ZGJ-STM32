//
// Created by 汤振迁 on 2026/4/23.
//
/******************************************************************************
 * tap_params.h - 丝锥参数表
 *
 * 修正内容：
 * 1. 删除文件末尾重复的头文件保护宏
 * 2. 添加 X 固件单位转换相关的宏定义 [6]
 * 3. 添加深度转角度函数声明（替代 tap_calc_pulses）
 * 4. 完善函数注释
 ******************************************************************************/
#ifndef __TAP_PARAMS_H
#define __TAP_PARAMS_H

#include <stdint.h>
#include <stdbool.h>

/* ---- 丝锥规格数量 ---- */
#define TAP_COUNT   12  // M1~M12 共12种规格

/* ---- X 固件参数限制 [4][6] ---- */
#define MOTOR_SPEED_MAX_01RPM   30000u  // 最大速度 0x7530 = 3000.0 RPM
#define MOTOR_CURRENT_MAX_MA    5000u   // 最大电流 0x1388 = 5000 mA
#define MOTOR_CURRENT_MIN_MA    100u    // 最小电流

/* ---- 丝锥默认参数结构体 ---- */
typedef struct {
    const char *name;           // 规格名称 "M1", "M1.2" ...
    float       pitch_mm;       // 螺距 (mm)
    float       max_depth_mm;   // 最大深度 (mm)
    uint16_t    default_speed;  // 默认输出轴转速 (RPM)
    uint16_t    protect_ma;     // 默认保护电流 (mA)
    float       retract_ratio;  // 默认退刀倍率
} TapDefault_t;

/* ---- 运行时可调参数结构体 ---- */
typedef struct {
    uint8_t     tap_index;      // 当前丝锥索引 (0~11)
    float       depth_mm;       // 攻丝深度 (mm)
    uint16_t    speed_rpm;      // 输出轴转速 (RPM)
    uint16_t    protect_ma;     // 保护电流 (mA)
    float       retract_ratio;  // 退刀倍率
} TapConfig_t;

/* ---- 默认参数表 ---- */
extern const TapDefault_t tap_defaults[TAP_COUNT];

/* ---- 参数加载 ---- */
void tap_params_load_default(TapConfig_t *cfg, uint8_t index);

/* ---- 深度/位置转换 ---- */
// 深度(mm) → 电机目标角度（0.1°单位，X固件）[6]
uint32_t tap_depth_to_angle(float depth_mm, float pitch_mm);

// 兼容旧接口（内部调用 tap_depth_to_angle）
int32_t tap_calc_pulses(float depth_mm, float pitch_mm);

/* ---- 速度转换 ---- */
// 用户设定转速(RPM) → 电机命令值（0.1RPM单位）[6]
uint16_t tap_get_motor_speed(uint16_t output_rpm);

// 退刀速度（0.1RPM单位）[6]
uint16_t tap_get_retract_speed(uint16_t output_rpm, float ratio);

// 电机返回值(0.1RPM) → 显示用RPM [6]
int16_t tap_motor_speed_to_rpm(int16_t speed_01rpm);

/* ---- 角度转换 ---- */
// 电机返回值(0.1°) → 显示用角度 [5]
float tap_motor_angle_to_deg(int32_t angle_01deg);

/* ---- 参数钳位 ---- */
// 保护电流钳位到合法范围 [4]
uint16_t tap_clamp_protect_ma(uint16_t ma);

#endif /* __TAP_PARAMS_H */