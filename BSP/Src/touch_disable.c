//
// Created by 汤振迁 on 2026/4/23.
//
/******************************************************************************
 * touch_disable.c - 拉高 T_CS 禁用 XPT2046
 ******************************************************************************/
#include "touch_disable.h"
#include "system_config.h"

void touch_disable_init(void) {
    __HAL_RCC_GPIOF_CLK_ENABLE();

    GPIO_InitTypeDef GPIO_InitStruct = {0};
    GPIO_InitStruct.Pin   = TOUCH_CS_PIN;       // PF11
    GPIO_InitStruct.Mode  = GPIO_MODE_OUTPUT_PP;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(TOUCH_CS_PORT, &GPIO_InitStruct);

    // T_CS 拉高，XPT2046 SPI 总线进入高阻态，不干扰其他信号
    HAL_GPIO_WritePin(TOUCH_CS_PORT, TOUCH_CS_PIN, GPIO_PIN_SET);
}