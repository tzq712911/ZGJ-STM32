/******************************************************************************
 * zdt_protocol.c - ZDT X57S 通讯协议实现（X 固件）
 ******************************************************************************/
#include "zdt_protocol.h"
#include "system_config.h"
#include <string.h>

extern UART_HandleTypeDef huart1;

ZDT_Status_t  zdt_status = {0};
ZDT_RxState_t zdt_rx     = {0};
ZDT_Debug_t   zdt_debug  = {0};

/* ---- 发送数据 ---- */
static void zdt_send(const uint8_t *data, uint8_t len) {
    HAL_UART_Transmit(&huart1, (uint8_t *)data, len, 50);
}

/* ---- 发送前统一清空接收状态 ---- */
static void zdt_prepare_rx(uint8_t func_code) {
    zdt_rx.last_func_code = func_code;
    zdt_rx.rx_len = 0;
    zdt_rx.rx_complete = false;
}

/* ---- 根据功能码获取期望帧长度 ---- */
static uint8_t get_expected_len(uint8_t func_code, const uint8_t *buf, uint8_t rx_len) {
    switch (func_code) {
    case 0x43:
        // 读取状态返回：buf[2] 是总帧长度（通常 0x25 = 37）[3]
        return (rx_len >= 3) ? buf[2] : 0;
    case 0xCD:  // 梯形位置返回：Addr + CD + status + 6B = 4字节
    case 0xFE:  // 急停返回
    case 0x0A:  // 清零返回
    case 0xF5:  // 读取到位标志返回
        return 4;
    case 0x83:  // 修改电流返回
    case 0x84:  // 修改细分返回
        return 4;
    default:
        return 4;  // 默认短帧
    }
}

/* ---- UART 接收（中断中逐字节调用）---- */
void zdt_rx_byte(uint8_t byte) {
    // 超时重置：距离上次接收超过 15ms 认为是新帧
    static uint32_t last_rx_tick = 0;
    uint32_t now = HAL_GetTick();
    if ((now - last_rx_tick) > 15) {
        zdt_rx.rx_len = 0;
    }
    last_rx_tick = now;

    // 防止溢出
    if (zdt_rx.rx_len >= sizeof(zdt_rx.rx_buf)) {
        zdt_rx.rx_len = 0;  // 溢出直接丢弃
        return;
    }

    zdt_rx.rx_buf[zdt_rx.rx_len++] = byte;

    // 至少收到 2 字节才能判断功能码
    if (zdt_rx.rx_len >= 2) {
        uint8_t func = zdt_rx.rx_buf[1];
        uint8_t expected = get_expected_len(func, zdt_rx.rx_buf, zdt_rx.rx_len);

        if (expected > 0 && zdt_rx.rx_len >= expected) {
            zdt_rx.rx_complete = true;
        }
    }
}

/* ---- 解析返回数据（主循环中调用）[3] ---- */
void zdt_parse_response(void) {
    if (!zdt_rx.rx_complete) return;

    uint8_t *buf = zdt_rx.rx_buf;
    uint8_t  len = zdt_rx.rx_len;

    // 保存调试数据
    memcpy(zdt_debug.raw_data, buf, (len < sizeof(zdt_debug.raw_data)) ? len : sizeof(zdt_debug.raw_data));
    zdt_debug.raw_len = len;
    zdt_debug.updated = true;
    if (len >= 4 && buf[2] == 0x9F) {
        zdt_rx.position_reached = true;
    }
    if (len < 4) {
        zdt_rx.rx_complete = false;
        zdt_rx.rx_len = 0;
        return;
    }

    uint8_t addr = buf[0];
    uint8_t func = buf[1];

    if (addr != MOTOR_ADDR && addr != 0x00) {
        zdt_rx.rx_complete = false;
        zdt_rx.rx_len = 0;
        return;
    }

    // 验证帧尾校验码
    if (buf[len - 1] != ZDT_CHECKSUM) {
        zdt_rx.rx_complete = false;
        zdt_rx.rx_len = 0;
        return;
    }

    // 解析 0x43 读取系统状态参数返回 [3]
    // 帧格式：Addr(1) + 43(1) + 总字节数(1) + 参数个数(1) + 数据 + 6B(1)
    if (func == 0x43 && len >= 37) {
        zdt_status.bus_voltage    = ((uint16_t)buf[4] << 8) | buf[5];
        zdt_status.bus_current    = ((uint16_t)buf[6] << 8) | buf[7];
        zdt_status.phase_current  = ((uint16_t)buf[8] << 8) | buf[9];
        zdt_status.encoder_raw    = ((uint16_t)buf[10] << 8) | buf[11];
        zdt_status.encoder_linear = (int16_t)(((uint16_t)buf[12] << 8) | buf[13]);

        // buf[14]: 符号1（目标位置符号）buf[15-18]: 目标位置 [3]
        uint8_t  sign1 = buf[14];
        uint32_t raw_pos = ((uint32_t)buf[15] << 24) |
                           ((uint32_t)buf[16] << 16) |
                           ((uint32_t)buf[17] << 8)  |
                           buf[18];
        zdt_status.target_position = (sign1 == 0x01) ? -(int32_t)raw_pos : (int32_t)raw_pos;

        // buf[19]: 符号2（转速符号）buf[20-21]: 实时转速 [3]
        uint8_t  sign2 = buf[19];
        uint16_t raw_speed = ((uint16_t)buf[20] << 8) | buf[21];
        zdt_status.realtime_speed = (sign2 == 0x01) ? -(int16_t)raw_speed : (int16_t)raw_speed;

        zdt_debug.parsed_pos = zdt_status.target_position;
        zdt_status.valid = true;
    }

    // 解析 0xCD 梯形位置返回状态
    if (func == 0xCD && len >= 4) {
        zdt_rx.last_rsp_code = buf[2];  // 02=成功, 9F/E2/EE=错误
    }

    zdt_rx.rx_complete = false;
    zdt_rx.rx_len = 0;
}

/* ---- 初始化 ---- */
void zdt_init(void) {
    memset(&zdt_status, 0, sizeof(zdt_status));
    memset(&zdt_rx, 0, sizeof(zdt_rx));
    memset(&zdt_debug, 0, sizeof(zdt_debug));
}

/* ---- 读取系统状态参数：Addr + 43 + 7A + 6B [3] ---- */
bool zdt_read_status(void) {
    uint8_t cmd[] = { MOTOR_ADDR, 0x43, 0x7A, ZDT_CHECKSUM };
    zdt_prepare_rx(0x43);
    zdt_send(cmd, sizeof(cmd));
    return true;
}

/* ---- 急停：Addr + FE + 98 + 6B ---- */
bool zdt_send_stop(void) {
    // 急停命令：Addr + FE + 98 + 6B
    uint8_t cmd[] = { MOTOR_ADDR, 0xFE, 0x98, ZDT_CHECKSUM };

    // 清空接收状态
    zdt_rx.last_func_code = 0xFE;
    zdt_rx.rx_len = 0;
    zdt_rx.rx_complete = false;
    zdt_rx.position_reached = false;  // 清除到位标志

    // 发送命令
    HAL_UART_Transmit(&huart1, cmd, sizeof(cmd), 50);

    // [FIX] 连续发送两次确保电机收到
    HAL_Delay(5);
    HAL_UART_Transmit(&huart1, cmd, sizeof(cmd), 50);

    return true;
}

/* ---- 清零当前位置：Addr + 0A + 6D + 6B ---- */
bool zdt_clear_position(void) {
    uint8_t cmd[] = { MOTOR_ADDR, 0x0A, 0x6D, ZDT_CHECKSUM };
    zdt_prepare_rx(0x0A);
    zdt_send(cmd, sizeof(cmd));
    return true;
}

/* ---- 修改闭环最大电流：Addr + 83 + 8A + store + current(2B) + 6B ---- */
bool zdt_set_max_current(uint16_t current_ma, uint8_t store) {
    uint8_t cmd[7];
    cmd[0] = MOTOR_ADDR;
    cmd[1] = 0x83;
    cmd[2] = 0x8A;
    cmd[3] = store;
    cmd[4] = (current_ma >> 8) & 0xFF;
    cmd[5] = current_ma & 0xFF;
    cmd[6] = ZDT_CHECKSUM;
    zdt_prepare_rx(0x83);
    zdt_send(cmd, sizeof(cmd));
    return true;
}

/* ---- 修改细分 [5] ---- */
bool zdt_set_microstep(uint8_t store, uint8_t value) {
    uint8_t cmd[] = { MOTOR_ADDR, 0x84, 0x8A, store, value, ZDT_CHECKSUM };
    zdt_prepare_rx(0x84);
    zdt_send(cmd, sizeof(cmd));
    return true;
}

/* ---- 梯形曲线加减速位置模式限电流控制 0xCD [1][5] ---- */
bool zdt_send_trapezoid_position(
    uint8_t  dir,
    uint16_t accel_acc,
    uint16_t decel_acc,
    uint16_t max_speed,
    uint32_t position,
    uint8_t  motion_mode,
    uint8_t  sync,
    uint16_t max_current)
{
    uint8_t cmd[18];
    cmd[0]  = MOTOR_ADDR;
    cmd[1]  = 0xCD;
    cmd[2]  = dir;
    cmd[3]  = (accel_acc >> 8) & 0xFF;
    cmd[4]  = accel_acc & 0xFF;
    cmd[5]  = (decel_acc >> 8) & 0xFF;
    cmd[6]  = decel_acc & 0xFF;
    cmd[7]  = (max_speed >> 8) & 0xFF;
    cmd[8]  = max_speed & 0xFF;
    cmd[9]  = (position >> 24) & 0xFF;
    cmd[10] = (position >> 16) & 0xFF;
    cmd[11] = (position >> 8) & 0xFF;
    cmd[12] = position & 0xFF;
    cmd[13] = motion_mode;
    cmd[14] = sync;
    cmd[15] = (max_current >> 8) & 0xFF;
    cmd[16] = max_current & 0xFF;
    cmd[17] = ZDT_CHECKSUM;

    zdt_prepare_rx(0xCD);
    zdt_send(cmd, sizeof(cmd));
    return true;
}