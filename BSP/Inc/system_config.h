/******************************************************************************
 * system_config.h - 全局配置、引脚定义、屏幕选择
 ******************************************************************************/
#ifndef __SYSTEM_CONFIG_H
#define __SYSTEM_CONFIG_H

#include "stm32f1xx_hal.h"

/* ---- 屏幕选择（取消注释对应行）---- */
#define DISPLAY_ILI9341_FSMC        // 当前测试：ZET6 + FSMC 16位并口
// #define DISPLAY_ST7789_SPI       // 量产：SPI屏

/* ---- 电机参数 ---- */
#define MOTOR_ADDR              0x01
#define MOTOR_BAUDRATE          115200
#define MOTOR_MICROSTEP         8
#define MOTOR_STEP_PER_REV      200
#define MOTOR_PULSE_PER_REV     (MOTOR_STEP_PER_REV * MOTOR_MICROSTEP)  // 1600
#define GEAR_RATIO              3
#define OUTPUT_PULSE_PER_REV    (MOTOR_PULSE_PER_REV * GEAR_RATIO)      // 4800
#define ZDT_CHECKSUM            0x6B

/* ---- 心跳保护 ---- */
#define HEARTBEAT_INTERVAL_MS   100     // 心跳/状态轮询间隔
#define HEARTBEAT_TIMEOUT_MS    300     // 电机侧心跳超时

/* ---- 状态轮询 ---- */
#define STATUS_POLL_INTERVAL_MS 100

/* ---- Flash 存储 ---- */
#define FLASH_STORAGE_PAGE_A    0x0807F000  // 倒数第2页
#define FLASH_STORAGE_PAGE_B    0x0807F800  // 最后1页
#define USER_FLASH_PAGE_SIZE         2048
#define FLASH_MAGIC             0xA5A5A5A5

/* ---- FSMC LCD 地址映射 ---- */
#define LCD_BASE_CMD            ((uint32_t)0x6C000000)
#define LCD_BASE_DATA           ((uint32_t)0x6C000800)  // A10 偏移
#define LCD_CMD                 (*((volatile uint16_t *)LCD_BASE_CMD))
#define LCD_DATA                (*((volatile uint16_t *)LCD_BASE_DATA))

/* ---- LCD 引脚 ---- */
#define LCD_BL_PORT             GPIOB
#define LCD_BL_PIN              GPIO_PIN_0

/* ---- 触摸屏禁用 ---- */
#define TOUCH_CS_PORT           GPIOF
#define TOUCH_CS_PIN            GPIO_PIN_11

/* ---- EC11 编码器 ---- */
#define ENC_TIM                 TIM4
#define ENC_A_PORT              GPIOB
#define ENC_A_PIN               GPIO_PIN_6
#define ENC_B_PORT              GPIOB
#define ENC_B_PIN               GPIO_PIN_7
#define ENC_BTN_PORT            GPIOC
#define ENC_BTN_PIN             GPIO_PIN_0

/* ---- 按钮 ---- */
#define TRIGGER_PORT            GPIOC
#define TRIGGER_PIN             GPIO_PIN_1
#define ESTOP_PORT              GPIOC
#define ESTOP_PIN               GPIO_PIN_2

/* ---- 指示 ---- */
#define LED_PORT                GPIOC
#define LED_PIN                 GPIO_PIN_3
#define BUZZER_PORT             GPIOB
#define BUZZER_PIN              GPIO_PIN_8

/* ---- 颜色定义 (RGB565) ---- */
#define COLOR_BLACK             0x0000
#define COLOR_WHITE             0xFFFF
#define COLOR_RED               0xF800
#define COLOR_GREEN             0x07E0
#define COLOR_BLUE              0x001F
#define COLOR_YELLOW            0xFFE0
#define COLOR_CYAN              0x07FF
#define COLOR_ORANGE            0xFD20
#define COLOR_DARKGRAY          0x7BEF
#define COLOR_LIGHTGRAY         0xC618
#define COLOR_BG                0x0000      // 背景色
#define COLOR_TEXT              0xFFFF      // 文字色
#define COLOR_HIGHLIGHT         0xFFE0      // 高亮色（黄色）
#define COLOR_ALARM             0xF800      // 报警色（红色）
#define COLOR_OK                0x07E0      // 正常色（绿色）

#endif /* __SYSTEM_CONFIG_H */