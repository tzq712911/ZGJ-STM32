/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2026 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include "tim.h"
#include "usart.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "system_config.h"
#include "display_hal.h"
#include "touch_disable.h"
#include "encoder.h"
#include "button.h"
#include "flash_storage.h"
#include "zdt_protocol.h"
#include "tap_params.h"
#include "menu.h"
#include "tft_ui.h"
#include "tapping_fsm.h"
#include "ili9341_fsmc.h"
#include <stdio.h>
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

/* USER CODE BEGIN PV */
static uint8_t uart1_rx_byte;
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{

  /* USER CODE BEGIN 1 */

  /* USER CODE END 1 */

  /* MCU Configuration--------------------------------------------------------*/

  /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
  HAL_Init();

  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* Configure the system clock */
  SystemClock_Config();

  /* USER CODE BEGIN SysInit */

  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_TIM4_Init();
  MX_USART1_UART_Init();
  MX_USART2_UART_Init();
  /* USER CODE BEGIN 2 */
  touch_disable_init();
  display_hal_init();
  ui_init();
  zdt_init();
  encoder_init();
  button_init();

  TapConfig_t saved_cfg;
  flash_storage_init();
  if (!flash_storage_load(&saved_cfg)) {
    tap_params_load_default(&saved_cfg, 6);
  }
  menu_init(&saved_cfg);
  fsm_init();

  // 开机画面
  ui_draw_string(20, 120, "攻丝机", COLOR_CYAN, COLOR_BG, 16);
  ui_draw_string(40, 160, "v1.0 Ready", COLOR_LIGHTGRAY, COLOR_BG, 16);
  HAL_Delay(800);

  // [FIX] 使用文件级的 uart1_rx_byte，和 ISR 回调用同一个变量
  HAL_UART_Receive_IT(&huart1, &uart1_rx_byte, 1);
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
    encoder_update();
    button_update();
    bool ui_dirty = false;
    if (!menu_is_locked()) {
      int8_t delta = encoder_get_delta();
      bool pressed = encoder_btn_pressed();
      if (delta != 0 || pressed) {
        menu_update(delta, pressed);
        ui_dirty = true;
      }
    }
    fsm_update();
    // UI 刷新
    static uint32_t last_ui = 0;
    uint32_t now = HAL_GetTick();
    if (ui_dirty || (now - last_ui) >= 100) {
      last_ui = now;
      FSM_State_e st = fsm_get_state();
      switch (st) {
      case FSM_IDLE:
        ui_draw_idle_screen(&menu_state); break;
      case FSM_TAP_INIT:
      case FSM_TAPPING:
      case FSM_RETRACT_INIT:
      case FSM_RETRACTING:
        ui_draw_running_screen(&fsm_info); break;
      case FSM_PAUSE_TAP:
      case FSM_PAUSE_RET:
        ui_draw_pause_screen(&fsm_info); break;
      case FSM_ALARM:
        ui_draw_alarm_screen(&fsm_info,
            fsm_info.alarm_msg ? fsm_info.alarm_msg : "报警"); break;
      case FSM_COMPLETE:
        ui_draw_complete_screen(&fsm_info); break;
      case FSM_ESTOP:
        ui_draw_alarm_screen(&fsm_info, "急停!"); break;
      default: break;  // [FIX] 添加 default
      }
    }
    // LED 心跳
    static uint32_t last_led = 0;
    if ((HAL_GetTick() - last_led) >= 500) {
      last_led = HAL_GetTick();
      HAL_GPIO_TogglePin(LED_PORT, LED_PIN);
    }
  }
  /* USER CODE END 3 */
}

/**
  * @brief System Clock Configuration
  * @retval None
  */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
  RCC_OscInitStruct.HSEState = RCC_HSE_ON;
  RCC_OscInitStruct.HSEPredivValue = RCC_HSE_PREDIV_DIV1;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
  RCC_OscInitStruct.PLL.PLLMUL = RCC_PLL_MUL9;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV2;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_2) != HAL_OK)
  {
    Error_Handler();
  }
}

/* USER CODE BEGIN 4 */
void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart) {
  if (huart->Instance == USART1) {
    zdt_rx_byte(uart1_rx_byte);
    HAL_UART_Receive_IT(huart, &uart1_rx_byte, 1);
  }
}
/* USER CODE END 4 */

/**
  * @brief  This function is executed in case of error occurrence.
  * @retval None
  */
void Error_Handler(void)
{
  /* USER CODE BEGIN Error_Handler_Debug */
  /* User can add his own implementation to report the HAL error return state */
  __disable_irq();
  while (1)
  {
  }
  /* USER CODE END Error_Handler_Debug */
}
#ifdef USE_FULL_ASSERT
/**
  * @brief  Reports the name of the source file and the source line number
  *         where the assert_param error has occurred.
  * @param  file: pointer to the source file name
  * @param  line: assert_param error line source number
  * @retval None
  */
void assert_failed(uint8_t *file, uint32_t line)
{
  /* USER CODE BEGIN 6 */
  /* User can add his own implementation to report the file name and line number,
     ex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */
