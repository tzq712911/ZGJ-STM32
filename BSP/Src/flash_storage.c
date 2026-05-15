//
// Created by 汤振迁 on 2026/4/23.
//
/******************************************************************************
 * flash_storage.c - Flash 模拟 EEPROM 实现（双页交替写入）
 ******************************************************************************/
#include "flash_storage.h"
#include "system_config.h"
#include <string.h>

static uint32_t current_write_count = 0;

/* ---- 简易 CRC32 ---- */
static uint32_t calc_crc32(const uint8_t *data, uint32_t len) {
    uint32_t crc = 0xFFFFFFFF;
    for (uint32_t i = 0; i < len; i++) {
        crc ^= data[i];
        for (uint8_t j = 0; j < 8; j++) {
            if (crc & 1)
                crc = (crc >> 1) ^ 0xEDB88320;
            else
                crc >>= 1;
        }
    }
    return ~crc;
}

/* ---- 读取一页记录 ---- */
static bool read_record(uint32_t addr, FlashRecord_t *rec) {
    memcpy(rec, (void *)addr, sizeof(FlashRecord_t));

    if (rec->magic != FLASH_MAGIC) return false;

    // 校验 CRC（不含 crc 字段本身）
    uint32_t crc = calc_crc32((uint8_t *)rec,
                               sizeof(FlashRecord_t) - sizeof(uint32_t));
    if (crc != rec->crc) return false;

    // 校验参数范围
    if (rec->config.tap_index >= TAP_COUNT) return false;

    return true;
}

/* ---- 擦除一页 ---- */
static bool erase_page(uint32_t addr) {
    HAL_FLASH_Unlock();

    FLASH_EraseInitTypeDef erase = {0};
    erase.TypeErase   = FLASH_TYPEERASE_PAGES;
    erase.PageAddress = addr;
    erase.NbPages     = 1;

    uint32_t error = 0;
    HAL_StatusTypeDef status = HAL_FLASHEx_Erase(&erase, &error);

    HAL_FLASH_Lock();
    return (status == HAL_OK);
}

/* ---- 写入一页记录 ---- */
static bool write_record(uint32_t addr, const FlashRecord_t *rec) {
    erase_page(addr);

    HAL_FLASH_Unlock();

    const uint16_t *src = (const uint16_t *)rec;
    uint32_t words = (sizeof(FlashRecord_t) + 1) / 2;  // 半字对齐

    for (uint32_t i = 0; i < words; i++) {
        if (HAL_FLASH_Program(FLASH_TYPEPROGRAM_HALFWORD,
                              addr + i * 2, src[i]) != HAL_OK) {
            HAL_FLASH_Lock();
            return false;
        }
    }

    HAL_FLASH_Lock();
    return true;
}

void flash_storage_init(void) {
    current_write_count = 0;
}

bool flash_storage_load(TapConfig_t *cfg) {
    FlashRecord_t recA, recB;
    bool validA = read_record(FLASH_STORAGE_PAGE_A, &recA);
    bool validB = read_record(FLASH_STORAGE_PAGE_B, &recB);

    if (validA && validB) {
        // 两页都有效，选写入次数大的（更新的）
        if (recB.write_count > recA.write_count) {
            *cfg = recB.config;
            current_write_count = recB.write_count;
        } else {
            *cfg = recA.config;
            current_write_count = recA.write_count;
        }
        return true;
    } else if (validA) {
        *cfg = recA.config;
        current_write_count = recA.write_count;
        return true;
    } else if (validB) {
        *cfg = recB.config;
        current_write_count = recB.write_count;
        return true;
    }

    return false;   // 两页都无效，需要加载默认值
}

bool flash_storage_save(const TapConfig_t *cfg) {
    current_write_count++;

    FlashRecord_t rec;
    rec.magic       = FLASH_MAGIC;
    rec.config      = *cfg;
    rec.write_count = current_write_count;
    rec.crc         = calc_crc32((uint8_t *)&rec,
                                  sizeof(FlashRecord_t) - sizeof(uint32_t));

    // 交替写入：奇数次写A页，偶数次写B页
    uint32_t addr = (current_write_count & 1)
                    ? FLASH_STORAGE_PAGE_A
                    : FLASH_STORAGE_PAGE_B;

    return write_record(addr, &rec);
}