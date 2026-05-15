//
// Created by 汤振迁 on 2026/4/24.
//

#ifndef __CN_FONT_H
#define __CN_FONT_H

#include <stdint.h>

typedef struct {
    uint8_t utf8[4];     // UTF-8 编码（中文3字节 + \0）
    uint8_t data[72];    // 24x24 字模 = 24列 x 3字节/列 = 72字节
} CnChar_t;

extern const CnChar_t cn_font_24[];
extern const uint16_t cn_font_24_count;

#endif

#ifndef ZGJ_CN_FONT_H
#define ZGJ_CN_FONT_H

#endif //ZGJ_CN_FONT_H