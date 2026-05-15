//
// Created by 汤振迁 on 2026/4/23.
//

#ifndef ZGJ_FLASH_STORAGE_H
#define ZGJ_FLASH_STORAGE_H

#endif //ZGJ_FLASH_STORAGE_H

/******************************************************************************
 * flash_storage.h - Flash 模拟 EEPROM 掉电记忆
 ******************************************************************************/
#ifndef __FLASH_STORAGE_H
#define __FLASH_STORAGE_H

#include "tap_params.h"
#include <stdbool.h>

// 存储结构（含校验）
typedef struct {
    uint32_t    magic;              // 0xA5A5A5A5
    TapConfig_t config;             // 攻丝参数
    uint32_t    write_count;        // 写入次数（用于双页选择）
    uint32_t    crc;                // CRC32 校验
} FlashRecord_t;

void flash_storage_init(void);
bool flash_storage_load(TapConfig_t *cfg);      // 加载参数，成功返回true
bool flash_storage_save(const TapConfig_t *cfg); // 保存参数

#endif /* __FLASH_STORAGE_H */