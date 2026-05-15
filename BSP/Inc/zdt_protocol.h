//
// Created by 汤振迁 on 2026/4/23.
//

/******************************************************************************
 * zdt_protocol.h - ZDT X57S 通讯协议封装
 ******************************************************************************/
#ifndef __ZDT_PROTOCOL_H
#define __ZDT_PROTOCOL_H

#include <stdint.h>
#include <stdbool.h>


/* ---- 返回码定义 ---- */
#define ZDT_RSP_OK              0x02    // 命令执行成功
#define ZDT_RSP_RUNNING         0x9F    // 电机正在运动中
#define ZDT_RSP_FAIL            0xE2    // 命令执行失败
#define ZDT_RSP_INVALID         0xEE    // 命令无效/参数错误

/* ---- 电机实时状态结构体 ---- */

typedef struct {
    uint16_t bus_voltage;       // 总线电压 (mV)
    uint16_t bus_current;       // 总线电流 (mA)
    uint16_t phase_current;     // 电机相电流 (mA)
    uint16_t encoder_raw;       // 编码器原始值
    int16_t  encoder_linear;    // 线性化编码器值
    int32_t  target_position;   // 目标位置 (脉冲)
    int32_t  realtime_position;  // 实时位置
    int16_t  realtime_speed;    // 实时转速 (RPM, 有符号)
    bool     valid;             // 数据是否有效
} ZDT_Status_t;

/* ---- 接收状态 ---- */
typedef struct {
    uint8_t  rx_buf[40];
    uint8_t  rx_len;
    bool     rx_complete;
    uint8_t  last_func_code;    // 最后发送的功能码

    bool     position_reached;   // 收到 9F 到位信号
    uint8_t  last_rsp_code;      // 最后返回状态码
} ZDT_RxState_t;

extern ZDT_Status_t  zdt_status;
extern ZDT_RxState_t zdt_rx;

/* ---- 初始化 ---- */
void zdt_init(void);

/* ---- 发送命令 ---- */
/* ---- 发送命令 ---- */

// 梯形曲线加减速位置模式限电流控制（X固件 0xCD）[1][5]
bool zdt_send_trapezoid_position(
    uint8_t  dir,           // 方向：0x00=CW, 0x01=CCW
    uint16_t accel_acc,     // 加速加速度：0-65535 RPM/S
    uint16_t decel_acc,     // 减速加速度：0-65535 RPM/S
    uint16_t max_speed,     // 最大速度：0-30000（保留1位小数，即0-3000.0RPM）
    uint32_t position,      // 位置角度：保留1位小数，值1=0.1°
    uint8_t  motion_mode,   // 运动模式：00=相对上一目标/01=绝对/02=相对当前
    uint8_t  sync,          // 同步标志：00=立即执行/01=缓存
    uint16_t max_current    // 最大电流：0-5000mA
);

// 急停
bool zdt_send_stop(void);

// 读取状态
bool zdt_read_status(void);

// 清零位置
bool zdt_clear_position(void);

// 修改闭环最大电流
bool zdt_set_max_current(uint16_t current_ma, uint8_t store);

// 修改细分
bool zdt_set_microstep(uint8_t store, uint8_t value);

/* ---- 接收解析 ---- */
void zdt_rx_byte(uint8_t byte);        // UART 接收中断中调用
void zdt_parse_response(void);         // 主循环中调用

/* ---- CRC8 校验 ---- */
uint8_t zdt_calc_crc8(uint8_t *p, uint8_t len);

// zdt_protocol.h 中添加
// 调试用结构体（添加在已有代码后面，#endif 之前）
typedef struct {
    uint8_t  raw_data[32];
    uint8_t  raw_len;
    int32_t  parsed_pos;
    bool     updated;
} ZDT_Debug_t;

extern ZDT_Debug_t zdt_debug;




#endif /* __ZDT_PROTOCOL_H */

#ifndef ZGJ_ZDT_PROTOCOL_H
#define ZGJ_ZDT_PROTOCOL_H

#endif //ZGJ_ZDT_PROTOCOL_H