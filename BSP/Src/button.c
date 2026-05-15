//
// Created by 汤振迁 on 2026/4/23.
//
/******************************************************************************
 * button.c - 触发按钮 + 急停按钮实现
 ******************************************************************************/
#include "button.h"
#include "system_config.h"

#define BTN_DEBOUNCE_MS  10

// 触发按钮状态
static bool     trig_raw = false;
static bool     trig_stable = false;
static bool     trig_last_stable = false;
static bool     trig_pressed_flag = false;
static bool     trig_released_flag = false;
static uint32_t trig_debounce_tick = 0;

// 急停按钮状态（常闭：正常=低电平，急停=高电平）
static bool     estop_raw = false;
static bool     estop_stable = false;
static uint32_t estop_debounce_tick = 0;

void button_init(void) {
    __HAL_RCC_GPIOC_CLK_ENABLE();

    GPIO_InitTypeDef GPIO_InitStruct = {0};

    // PC1 - 触发按钮（上拉，按下=低电平）
    GPIO_InitStruct.Pin  = TRIGGER_PIN;
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    HAL_GPIO_Init(TRIGGER_PORT, &GPIO_InitStruct);

    // PC2 - 急停状态读取（上拉，常闭=低电平，急停断开=高电平）
    GPIO_InitStruct.Pin  = ESTOP_PIN;
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    HAL_GPIO_Init(ESTOP_PORT, &GPIO_InitStruct);
}

void button_update(void) {
    uint32_t now = HAL_GetTick();

    // ---- 触发按钮消抖 ----
    bool raw = (HAL_GPIO_ReadPin(TRIGGER_PORT, TRIGGER_PIN) == GPIO_PIN_RESET);
    if (raw != trig_raw) {
        trig_raw = raw;
        trig_debounce_tick = now;
    }
    if ((now - trig_debounce_tick) >= BTN_DEBOUNCE_MS) {
        trig_last_stable = trig_stable;
        trig_stable = trig_raw;

        if (trig_stable && !trig_last_stable) {
            trig_pressed_flag = true;
        }
        if (!trig_stable && trig_last_stable) {
            trig_released_flag = true;
        }
    }

    // ---- 急停按钮消抖 ----
    bool eraw = (HAL_GPIO_ReadPin(ESTOP_PORT, ESTOP_PIN) == GPIO_PIN_SET);  // 高=急停
    if (eraw != estop_raw) {
        estop_raw = eraw;
        estop_debounce_tick = now;
    }
    if ((now - estop_debounce_tick) >= BTN_DEBOUNCE_MS) {
        estop_stable = estop_raw;
    }
}

bool trigger_is_held(void) {
    return trig_stable;
}

bool trigger_just_pressed(void) {
    if (trig_pressed_flag) {
        trig_pressed_flag = false;
        return true;
    }
    return false;
}

bool trigger_just_released(void) {
    if (trig_released_flag) {
        trig_released_flag = false;
        return true;
    }
    return false;
}

bool estop_is_active(void) {
    return false;
    // return estop_stable;
}