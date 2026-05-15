//
// Created by 汤振迁 on 2026/4/23.
//
/******************************************************************************
 * encoder.c - EC11 旋转编码器实现
 ******************************************************************************/
#include "encoder.h"
#include "system_config.h"
extern TIM_HandleTypeDef htim4;
static int16_t  last_count = 0;
static int8_t   delta = 0;

// 按键状态
static bool     btn_raw = false;
static bool     btn_last = false;
static bool     btn_pressed_flag = false;
static bool     btn_held_flag = false;
static uint32_t btn_debounce_tick = 0;

#define BTN_DEBOUNCE_MS  20

// void encoder_init(void) {
//     // 使能时钟
//     __HAL_RCC_GPIOB_CLK_ENABLE();
//     __HAL_RCC_GPIOC_CLK_ENABLE();
//     __HAL_RCC_TIM4_CLK_ENABLE();
//
//     // PB6 (TIM4_CH1) PB7 (TIM4_CH2) - 编码器A/B相
//     GPIO_InitTypeDef GPIO_InitStruct = {0};
//     GPIO_InitStruct.Pin  = ENC_A_PIN | ENC_B_PIN;
//     GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
//     GPIO_InitStruct.Pull = GPIO_PULLUP;
//     HAL_GPIO_Init(ENC_A_PORT, &GPIO_InitStruct);
//
//     // PC0 - 编码器按键
//     GPIO_InitStruct.Pin  = ENC_BTN_PIN;
//     GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
//     GPIO_InitStruct.Pull = GPIO_PULLUP;
//     HAL_GPIO_Init(ENC_BTN_PORT, &GPIO_InitStruct);
//
//     // TIM4 编码器模式
//     htim_enc.Instance               = ENC_TIM;
//     htim_enc.Init.Prescaler         = 0;
//     htim_enc.Init.CounterMode       = TIM_COUNTERMODE_UP;
//     htim_enc.Init.Period            = 0xFFFF;
//     htim_enc.Init.ClockDivision     = TIM_CLOCKDIVISION_DIV1;
//     htim_enc.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
//
//     TIM_Encoder_InitTypeDef sConfig = {0};
//     sConfig.EncoderMode  = TIM_ENCODERMODE_TI12;
//     sConfig.IC1Polarity  = TIM_ICPOLARITY_RISING;
//     sConfig.IC1Selection = TIM_ICSELECTION_DIRECTTI;
//     sConfig.IC1Prescaler = TIM_ICPSC_DIV1;
//     sConfig.IC1Filter    = 6;   // 滤波，消抖
//     sConfig.IC2Polarity  = TIM_ICPOLARITY_RISING;
//     sConfig.IC2Selection = TIM_ICSELECTION_DIRECTTI;
//     sConfig.IC2Prescaler = TIM_ICPSC_DIV1;
//     sConfig.IC2Filter    = 6;
//
//     HAL_TIM_Encoder_Init(&htim_enc, &sConfig);
//     HAL_TIM_Encoder_Start(&htim_enc, TIM_CHANNEL_ALL);
//
//     // 初始化计数器
//     __HAL_TIM_SET_COUNTER(&htim_enc, 0x7FFF);
//     last_count = 0x7FFF;
// }
void encoder_init(void) {
    // GPIO 和 TIM4 基础配置已由 CubeMX MX_TIM4_Init() 完成
    // 这里只需要启动编码器模式
    extern TIM_HandleTypeDef htim4;
    HAL_TIM_Encoder_Start(&htim4, TIM_CHANNEL_ALL);
    __HAL_TIM_SET_COUNTER(&htim4, 0x7FFF);
    last_count = 0x7FFF;
}

void encoder_update(void) {
    // 读取旋转增量
    int16_t current = (int16_t)__HAL_TIM_GET_COUNTER(&htim4);
    int16_t diff = current - last_count;

    // EC11 每格产生4个边沿（TI12模式），除以4得到实际格数
    delta = 0;
    if (diff >= 4) {
        delta = diff / 4;
        last_count += delta * 4;
    } else if (diff <= -4) {
        delta = diff / 4;
        last_count += delta * 4;
    }

    // 按键消抖
    bool raw = (HAL_GPIO_ReadPin(ENC_BTN_PORT, ENC_BTN_PIN) == GPIO_PIN_RESET);
    uint32_t now = HAL_GetTick();

    if (raw != btn_raw) {
        btn_raw = raw;
        btn_debounce_tick = now;
    }

    if ((now - btn_debounce_tick) >= BTN_DEBOUNCE_MS) {
        bool stable = btn_raw;
        if (stable && !btn_last) {
            btn_pressed_flag = true;    // 上升沿：刚按下
        }
        btn_held_flag = stable;
        btn_last = stable;
    }
}

int8_t encoder_get_delta(void) {
    int8_t d = delta;
    delta = 0;
    return d;
}

bool encoder_btn_pressed(void) {
    if (btn_pressed_flag) {
        btn_pressed_flag = false;
        return true;
    }
    return false;
}

bool encoder_btn_held(void) {
    return btn_held_flag;
}