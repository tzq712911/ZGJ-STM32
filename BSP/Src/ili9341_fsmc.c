//
// Created by 汤振迁 on 2026/4/23.
//
/******************************************************************************
 * ili9341_fsmc.c - ILI9341 FSMC 16位并口驱动实现
 ******************************************************************************/
#include "ili9341_fsmc.h"
#include "system_config.h"
#include <stdio.h>
#include <string.h>
/* ---- 驱动实例 ---- */
Display_Driver_t ili9341_fsmc_driver = {
    .init       = ili9341_fsmc_init,
    .write_cmd  = ili9341_fsmc_write_cmd,
    .write_data = ili9341_fsmc_write_data,
    .set_window = ili9341_fsmc_set_window,
    .fill_rect  = ili9341_fsmc_fill_rect,
    .draw_pixel = ili9341_fsmc_draw_pixel,
    .backlight  = ili9341_fsmc_backlight,
    .width      = 240,
    .height     = 320,
};

/* ---- 底层读写 ---- */
void ili9341_fsmc_write_cmd(uint16_t cmd) {
    LCD_CMD = cmd;
}

void ili9341_fsmc_write_data(uint16_t data) {
    LCD_DATA = data;
}

static uint16_t ili9341_read_data(void) {
    return LCD_DATA;
}

/* ---- 读取驱动IC ID ---- */
static uint16_t ili9341_read_id(void) {
    ili9341_fsmc_write_cmd(0xD3);       // 读ID4命令
    (void)ili9341_read_data();          // 第1次读：dummy
    (void)ili9341_read_data();          // 第2次读：0x00
    uint16_t id = ili9341_read_data();  // 第3次读：0x93
    id <<= 8;
    id |= ili9341_read_data();          // 第4次读：0x41
    return id;                          // 返回 0x9341
}

/* ---- FSMC 外设初始化 ---- */
static void fsmc_gpio_init(void) {
    GPIO_InitTypeDef GPIO_InitStruct = {0};

    // 使能时钟
    __HAL_RCC_GPIOD_CLK_ENABLE();
    __HAL_RCC_GPIOE_CLK_ENABLE();
    __HAL_RCC_GPIOG_CLK_ENABLE();
    __HAL_RCC_GPIOB_CLK_ENABLE();
    __HAL_RCC_FSMC_CLK_ENABLE();

    // FSMC 数据线 D0~D15
    // PD14(D0) PD15(D1) PD0(D2) PD1(D3)
    GPIO_InitStruct.Pin   = GPIO_PIN_0 | GPIO_PIN_1 | GPIO_PIN_8 |
                            GPIO_PIN_9 | GPIO_PIN_10 | GPIO_PIN_14 | GPIO_PIN_15;
    GPIO_InitStruct.Mode  = GPIO_MODE_AF_PP;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    HAL_GPIO_Init(GPIOD, &GPIO_InitStruct);

    // PE7(D4)~PE15(D12)
    GPIO_InitStruct.Pin   = GPIO_PIN_7 | GPIO_PIN_8 | GPIO_PIN_9 |
                            GPIO_PIN_10 | GPIO_PIN_11 | GPIO_PIN_12 |
                            GPIO_PIN_13 | GPIO_PIN_14 | GPIO_PIN_15;
    HAL_GPIO_Init(GPIOE, &GPIO_InitStruct);

    // FSMC 控制线
    // PD4(NOE/RD) PD5(NWE/WR)
    GPIO_InitStruct.Pin = GPIO_PIN_4 | GPIO_PIN_5;
    HAL_GPIO_Init(GPIOD, &GPIO_InitStruct);

    // PG0(A10/RS) PG12(NE4/CS)
    GPIO_InitStruct.Pin = GPIO_PIN_0 | GPIO_PIN_12;
    HAL_GPIO_Init(GPIOG, &GPIO_InitStruct);

    // 背光 PB0
    GPIO_InitStruct.Pin   = LCD_BL_PIN;
    GPIO_InitStruct.Mode  = GPIO_MODE_OUTPUT_PP;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(LCD_BL_PORT, &GPIO_InitStruct);
}

static void fsmc_config(void) {
    FSMC_NORSRAM_TimingTypeDef readTiming  = {0};
    FSMC_NORSRAM_TimingTypeDef writeTiming = {0};

    // 读时序（稍慢，保证稳定）
    readTiming.AddressSetupTime      = 0x0F;
    readTiming.AddressHoldTime       = 0x0F;
    readTiming.DataSetupTime         = 60;
    readTiming.BusTurnAroundDuration = 0x00;
    readTiming.CLKDivision           = 0x00;
    readTiming.DataLatency           = 0x00;
    readTiming.AccessMode            = FSMC_ACCESS_MODE_A;

    // 写时序（快速）
    writeTiming.AddressSetupTime      = 0x03;
    writeTiming.AddressHoldTime       = 0x00;
    writeTiming.DataSetupTime         = 0x03;
    writeTiming.BusTurnAroundDuration = 0x00;
    writeTiming.CLKDivision           = 0x00;
    writeTiming.DataLatency           = 0x00;
    writeTiming.AccessMode            = FSMC_ACCESS_MODE_A;

    FSMC_NORSRAM_InitTypeDef fsmc = {0};
    fsmc.NSBank               = FSMC_NORSRAM_BANK4;        // NE4
    fsmc.DataAddressMux       = FSMC_DATA_ADDRESS_MUX_DISABLE;
    fsmc.MemoryType           = FSMC_MEMORY_TYPE_SRAM;
    fsmc.MemoryDataWidth      = FSMC_NORSRAM_MEM_BUS_WIDTH_16;
    fsmc.BurstAccessMode      = FSMC_BURST_ACCESS_MODE_DISABLE;
    fsmc.WaitSignalPolarity   = FSMC_WAIT_SIGNAL_POLARITY_LOW;
    fsmc.WrapMode             = FSMC_WRAP_MODE_DISABLE;
    fsmc.WaitSignalActive     = FSMC_WAIT_TIMING_BEFORE_WS;
    fsmc.WriteOperation       = FSMC_WRITE_OPERATION_ENABLE;
    fsmc.WaitSignal           = FSMC_WAIT_SIGNAL_DISABLE;
    fsmc.ExtendedMode         = FSMC_EXTENDED_MODE_ENABLE;  // 读写不同时序
    fsmc.AsynchronousWait     = FSMC_ASYNCHRONOUS_WAIT_DISABLE;
    fsmc.WriteBurst           = FSMC_WRITE_BURST_DISABLE;

    FSMC_NORSRAM_Init(FSMC_NORSRAM_DEVICE, &fsmc);
    FSMC_NORSRAM_Timing_Init(FSMC_NORSRAM_DEVICE, &readTiming, FSMC_NORSRAM_BANK4);
    FSMC_NORSRAM_Extended_Timing_Init(FSMC_NORSRAM_EXTENDED_DEVICE,
                                       &writeTiming, FSMC_NORSRAM_BANK4,
                                       FSMC_ACCESS_MODE_A);
    __FSMC_NORSRAM_ENABLE(FSMC_NORSRAM_DEVICE, FSMC_NORSRAM_BANK4);
}

/* ---- ILI9341 初始化序列 ---- */
static void ili9341_reg_init(void) {
    ili9341_fsmc_write_cmd(0x11);   // Sleep Out
    HAL_Delay(120);

    ili9341_fsmc_write_cmd(0x36);   // Memory Data Access Control
    ili9341_fsmc_write_data(0x00);  // ← 改为 0x00（RGB 顺序）

    ili9341_fsmc_write_cmd(0x3A);   // Interface Pixel Format
    ili9341_fsmc_write_data(0x55);  // 16bit/pixel (RGB565)

    ili9341_fsmc_write_cmd(0xB2);   // Porch Setting
    ili9341_fsmc_write_data(0x0C);
    ili9341_fsmc_write_data(0x0C);
    ili9341_fsmc_write_data(0x00);
    ili9341_fsmc_write_data(0x33);
    ili9341_fsmc_write_data(0x33);

    ili9341_fsmc_write_cmd(0xB7);
    ili9341_fsmc_write_data(0x35);

    ili9341_fsmc_write_cmd(0xBB);
    ili9341_fsmc_write_data(0x19);

    ili9341_fsmc_write_cmd(0xC0);
    ili9341_fsmc_write_data(0x2C);

    ili9341_fsmc_write_cmd(0xC2);
    ili9341_fsmc_write_data(0x01);

    ili9341_fsmc_write_cmd(0xC3);
    ili9341_fsmc_write_data(0x12);

    ili9341_fsmc_write_cmd(0xC4);
    ili9341_fsmc_write_data(0x20);

    ili9341_fsmc_write_cmd(0xC6);
    ili9341_fsmc_write_data(0x0F);

    ili9341_fsmc_write_cmd(0xD0);
    ili9341_fsmc_write_data(0xA4);
    ili9341_fsmc_write_data(0xA1);

    ili9341_fsmc_write_cmd(0xE0);   // Positive Gamma
    ili9341_fsmc_write_data(0xD0); ili9341_fsmc_write_data(0x04);
    ili9341_fsmc_write_data(0x0D); ili9341_fsmc_write_data(0x11);
    ili9341_fsmc_write_data(0x13); ili9341_fsmc_write_data(0x2B);
    ili9341_fsmc_write_data(0x3F); ili9341_fsmc_write_data(0x54);
    ili9341_fsmc_write_data(0x4C); ili9341_fsmc_write_data(0x18);
    ili9341_fsmc_write_data(0x0D); ili9341_fsmc_write_data(0x0B);
    ili9341_fsmc_write_data(0x1F); ili9341_fsmc_write_data(0x23);

    ili9341_fsmc_write_cmd(0xE1);   // Negative Gamma
    ili9341_fsmc_write_data(0xD0); ili9341_fsmc_write_data(0x04);
    ili9341_fsmc_write_data(0x0C); ili9341_fsmc_write_data(0x11);
    ili9341_fsmc_write_data(0x13); ili9341_fsmc_write_data(0x2C);
    ili9341_fsmc_write_data(0x3F); ili9341_fsmc_write_data(0x44);
    ili9341_fsmc_write_data(0x51); ili9341_fsmc_write_data(0x2F);
    ili9341_fsmc_write_data(0x1F); ili9341_fsmc_write_data(0x1F);
    ili9341_fsmc_write_data(0x20); ili9341_fsmc_write_data(0x23);

    ili9341_fsmc_write_cmd(0x20);   // Display Inversion On（先保留）

    ili9341_fsmc_write_cmd(0x29);   // Display ON
}

/* ---- 公开接口实现 ---- */
void ili9341_fsmc_init(void) {
    fsmc_gpio_init();
    fsmc_config();
    HAL_Delay(50);
    // ---- 读取多种可能的 ID ----
    extern UART_HandleTypeDef huart1;
    char buf[128];
    // 方法1：读 0xD3（ILI9341 返回 0x9341）
    uint16_t id_9341 = ili9341_read_id();
    sprintf(buf, "ID(0xD3): 0x%04X\r\n", id_9341);
    HAL_UART_Transmit(&huart1, (uint8_t*)buf, strlen(buf), 100);
    // 方法2：读寄存器 0x0000（ILI9325/ILI9328 返回 0x9325/0x9328）
    LCD_CMD = 0x0000;
    uint16_t id_9325 = LCD_DATA;
    sprintf(buf, "ID(0x00): 0x%04X\r\n", id_9325);
    HAL_UART_Transmit(&huart1, (uint8_t*)buf, strlen(buf), 100);
    // 方法3：读 0x04（ST7789 返回 0x8552）
    LCD_CMD = 0x04;
    (void)LCD_DATA;  // dummy
    uint16_t st1 = LCD_DATA;
    uint16_t st2 = LCD_DATA;
    sprintf(buf, "ID(0x04): 0x%02X%02X\r\n", st1 & 0xFF, st2 & 0xFF);
    HAL_UART_Transmit(&huart1, (uint8_t*)buf, strlen(buf), 100);
    // 先停住，不执行后续初始化
    ili9341_fsmc_backlight(1);

    ili9341_reg_init();
}

void ili9341_fsmc_set_window(uint16_t x1, uint16_t y1,
                              uint16_t x2, uint16_t y2) {
    ili9341_fsmc_write_cmd(0x2A);   // Column Address Set
    ili9341_fsmc_write_data(x1 >> 8);
    ili9341_fsmc_write_data(x1 & 0xFF);
    ili9341_fsmc_write_data(x2 >> 8);
    ili9341_fsmc_write_data(x2 & 0xFF);

    ili9341_fsmc_write_cmd(0x2B);   // Page Address Set
    ili9341_fsmc_write_data(y1 >> 8);
    ili9341_fsmc_write_data(y1 & 0xFF);
    ili9341_fsmc_write_data(y2 >> 8);
    ili9341_fsmc_write_data(y2 & 0xFF);

    ili9341_fsmc_write_cmd(0x2C);   // Memory Write
}

void ili9341_fsmc_fill_rect(uint16_t x1, uint16_t y1,
                             uint16_t x2, uint16_t y2, uint16_t color) {
    ili9341_fsmc_set_window(x1, y1, x2, y2);
    uint32_t total = (uint32_t)(x2 - x1 + 1) * (y2 - y1 + 1);
    for (uint32_t i = 0; i < total; i++) {
        LCD_DATA = color;
    }
}
// draw_pixel 还原
void ili9341_fsmc_draw_pixel(uint16_t x, uint16_t y, uint16_t color) {
    ili9341_fsmc_set_window(x, y, x, y);
    LCD_DATA = color;
}

void ili9341_fsmc_backlight(uint8_t on) {
    HAL_GPIO_WritePin(LCD_BL_PORT, LCD_BL_PIN,
                      on ? GPIO_PIN_SET : GPIO_PIN_RESET);
}
void lcd_draw_pixel(uint16_t x, uint16_t y, uint16_t color) {
    lcd_set_cursor(x, y);
    LCD_CMD  = 0x2C;
    LCD_DATA = color;
}
void lcd_set_cursor(uint16_t x, uint16_t y) {
    // 设置列地址 (0x2A)
    LCD_CMD = 0x2A;
    LCD_DATA = (x >> 8) & 0xFF;
    LCD_DATA = x & 0xFF;
    LCD_DATA = (x >> 8) & 0xFF;
    LCD_DATA = x & 0xFF;

    // 设置行地址 (0x2B)
    LCD_CMD = 0x2B;
    LCD_DATA = (y >> 8) & 0xFF;
    LCD_DATA = y & 0xFF;
    LCD_DATA = (y >> 8) & 0xFF;
    LCD_DATA = y & 0xFF;
}
void lcd_fill(uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2, uint16_t color) {
    lcd_set_cursor(x1, y1);
    ili9341_fsmc_set_window(x1, y1, x2 - 1, y2 - 1);
    LCD_CMD = 0x2C;
    uint32_t total = (uint32_t)(x2 - x1) * (y2 - y1);
    for (uint32_t i = 0; i < total; i++) {
        LCD_DATA = color;
    }
}